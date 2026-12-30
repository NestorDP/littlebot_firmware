#!/usr/bin/env bash

# =============================================================================
# Littlebot Firmware
# ARM GNU Toolchain installation script
#
# Downloads, validates and installs a pinned ARM GNU Toolchain distribution.
# =============================================================================

set -Eeuo pipefail

umask 022


# Directory configuration
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "${SCRIPT_DIR}/../.." && pwd)"

CONFIG_FILE="${PROJECT_ROOT}/tools/config/versions.env"

TOOLS_DIR="${PROJECT_ROOT}/.tools"

DOWNLOADS_DIR="${TOOLS_DIR}/downloads"
CACHE_DIR="${DOWNLOADS_DIR}/arm-gnu"

TOOLCHAINS_DIR="${TOOLS_DIR}/toolchains"
INSTALL_DIR="${TOOLCHAINS_DIR}/arm-none-eabi"

METADATA_FILE="${INSTALL_DIR}/.installation"

TEMP_DIR=""
TEMP_ARCHIVE=""


# Logging functions
log_info()
{
    printf '[INFO] %s\n' "$*"
}

log_success()
{
    printf '[OK] %s\n' "$*"
}

log_warning()
{
    printf '[WARNING] %s\n' "$*" >&2
}

log_error()
{
    printf '[ERROR] %s\n' "$*" >&2
}

die()
{
    log_error "$*"
    exit 1
}


# Temporary resource cleanup
cleanup()
{
    if [[ -n "${TEMP_DIR}" && -d "${TEMP_DIR}" ]]; then
        rm -rf -- "${TEMP_DIR}"
    fi

    if [[ -n "${TEMP_ARCHIVE}" && -f "${TEMP_ARCHIVE}" ]]; then
        rm -f -- "${TEMP_ARCHIVE}"
    fi
}

trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM


# Execution environment validation
check_execution_environment()
{
    if [[ "${EUID}" -eq 0 ]]; then
        die "Do not execute this script as root or using sudo"
    fi
}

require_command()
{
    local command_name="$1"

    command -v "${command_name}" >/dev/null 2>&1 ||
        die "Required utility not found: ${command_name}"
}


# Configuration loading
load_configuration()
{
    log_info "Loading dependency configuration"

    [[ -f "${CONFIG_FILE}" ]] ||
        die "Configuration file not found: ${CONFIG_FILE}"

    # Load the trusted repository configuration.
    # shellcheck source-path=SCRIPTDIR
    # shellcheck source=../config/versions.env
    source "${CONFIG_FILE}"

    [[ -n "${ARM_GNU_VERSION:-}" ]] ||
        die "ARM_GNU_VERSION is not defined"

    [[ -n "${ARM_GNU_GCC_VERSION:-}" ]] ||
        die "ARM_GNU_GCC_VERSION is not defined"

    [[ -n "${ARM_GNU_TARGET:-}" ]] ||
        die "ARM_GNU_TARGET is not defined"

    [[ "${ARM_GNU_VERSION}" =~ ^[0-9]+\.[0-9]+\.rel[0-9]+$ ]] ||
        die "Invalid ARM GNU Toolchain release"

    [[ "${ARM_GNU_GCC_VERSION}" =~ ^[0-9]+(\.[0-9]+)+$ ]] ||
        die "Invalid GCC version"

    [[ "${ARM_GNU_TARGET}" == "arm-none-eabi" ]] ||
        die "Unsupported compiler target: ${ARM_GNU_TARGET}"

    log_success "Required toolchain release: ${ARM_GNU_VERSION}"
    log_success "Required GCC version: ${ARM_GNU_GCC_VERSION}"
}


# Host detection
detect_host()
{
    log_info "Detecting host platform"

    HOST_OS="$(uname -s)"
    HOST_ARCH="$(uname -m)"

    [[ "${HOST_OS}" == "Linux" ]] ||
        die "Unsupported host operating system: ${HOST_OS}"

    case "${HOST_ARCH}" in
        x86_64|aarch64)
            ;;

        *)
            die "Unsupported host architecture: ${HOST_ARCH}"
            ;;
    esac

    log_success "Host operating system: ${HOST_OS}"
    log_success "Host architecture: ${HOST_ARCH}"
}


# Distribution selection
select_distribution()
{
    log_info "Selecting toolchain distribution"

    case "${HOST_ARCH}" in
        x86_64)
            ARCHIVE_NAME="${ARM_GNU_ARCHIVE_X86_64:-}"
            ARCHIVE_URL="${ARM_GNU_URL_X86_64:-}"
            ARCHIVE_SHA256="${ARM_GNU_SHA256_X86_64:-}"
            ;;

        aarch64)
            ARCHIVE_NAME="${ARM_GNU_ARCHIVE_AARCH64:-}"
            ARCHIVE_URL="${ARM_GNU_URL_AARCH64:-}"
            ARCHIVE_SHA256="${ARM_GNU_SHA256_AARCH64:-}"
            ;;
    esac

    [[ -n "${ARCHIVE_NAME}" ]] ||
        die "Archive filename is not configured"

    [[ -n "${ARCHIVE_URL}" ]] ||
        die "Archive URL is not configured"

    [[ "${ARCHIVE_NAME}" =~ ^[a-zA-Z0-9._-]+\.tar\.xz$ ]] ||
        die "Invalid archive filename"

    [[ "${ARCHIVE_URL}" == https://* ]] ||
        die "Toolchain download URL must use HTTPS"

    [[ "${ARCHIVE_SHA256}" =~ ^[a-fA-F0-9]{64}$ ]] ||
        die "Invalid archive SHA256 checksum"

    ARCHIVE_SHA256="${ARCHIVE_SHA256,,}"

    ARCHIVE_PATH="${CACHE_DIR}/${ARCHIVE_NAME}"

    log_success "Selected archive: ${ARCHIVE_NAME}"
}


# Installation path validation
validate_local_paths()
{
    local directory

    for directory in \
        "${TOOLS_DIR}" \
        "${DOWNLOADS_DIR}" \
        "${CACHE_DIR}" \
        "${TOOLCHAINS_DIR}" \
        "${INSTALL_DIR}"
    do
        [[ ! -L "${directory}" ]] ||
            die "Symbolic link not allowed: ${directory}"
    done
}


# Archive checksum validation
verify_checksum()
{
    local archive_path="$1"
    local actual_checksum

    [[ -f "${archive_path}" && ! -L "${archive_path}" ]] ||
        return 1

    actual_checksum="$(sha256sum -- "${archive_path}")" ||
        return 1

    actual_checksum="${actual_checksum%% *}"

    if [[ "${actual_checksum}" != "${ARCHIVE_SHA256}" ]]; then
        log_warning "Archive checksum mismatch"
        log_warning "Expected: ${ARCHIVE_SHA256}"
        log_warning "Actual:   ${actual_checksum}"

        return 1
    fi

    return 0
}


# Archive download and cache management
download_archive()
{
    require_command sha256sum

    mkdir -p -- "${CACHE_DIR}" ||
        die "Unable to create download cache"

    # Reuse a previously validated archive.
    if [[ -f "${ARCHIVE_PATH}" ]]; then
        log_info "Checking cached archive"

        if verify_checksum "${ARCHIVE_PATH}"; then
            log_success "Cached archive checksum verified"
            return 0
        fi

        log_warning "Cached archive is invalid; downloading again"
    fi

    require_command curl

    TEMP_ARCHIVE="$(mktemp "${CACHE_DIR}/.download.XXXXXX")" ||
        die "Unable to create temporary download file"

    log_info "Downloading ARM GNU Toolchain"
    log_info "URL: ${ARCHIVE_URL}"

    curl \
        --fail \
        --location \
        --show-error \
        --proto '=https' \
        --proto-redir '=https' \
        --retry 3 \
        --connect-timeout 30 \
        --output "${TEMP_ARCHIVE}" \
        "${ARCHIVE_URL}" ||
        die "Toolchain download failed"

    log_info "Validating downloaded archive"

    verify_checksum "${TEMP_ARCHIVE}" ||
        die "Downloaded archive integrity verification failed"

    log_success "Downloaded archive checksum verified"

    mv -fT -- "${TEMP_ARCHIVE}" "${ARCHIVE_PATH}" ||
        die "Unable to store archive in download cache"

    TEMP_ARCHIVE=""

    log_success "Archive stored in download cache"
}


# Toolchain structure validation
validate_toolchain_structure()
{
    local toolchain_path="$1"
    local executable

    local required_executables=(
        "gcc"
        "g++"
        "as"
        "ld"
        "ar"
        "objcopy"
        "objdump"
        "size"
        "nm"
        "readelf"
        "gdb"
    )

    [[ -d "${toolchain_path}" ]] || return 1

    [[ -d "${toolchain_path}/bin" ]] || return 1
    [[ -d "${toolchain_path}/lib" ]] || return 1
    [[ -d "${toolchain_path}/${ARM_GNU_TARGET}" ]] || return 1

    for executable in "${required_executables[@]}"; do
        if [[ ! -f "${toolchain_path}/bin/${ARM_GNU_TARGET}-${executable}" ||
              ! -x "${toolchain_path}/bin/${ARM_GNU_TARGET}-${executable}" ]]; then

            log_warning "Missing or invalid executable: ${ARM_GNU_TARGET}-${executable}"

            return 1
        fi
    done

    return 0
}


# Compiler validation
validate_compiler()
{
    local toolchain_path="$1"

    local compiler
    local compiler_version
    local compiler_target
    local compiler_banner
    local expected_release

    compiler="${toolchain_path}/bin/${ARM_GNU_TARGET}-gcc"

    compiler_version="$("${compiler}" -dumpfullversion)" ||
        return 1

    compiler_target="$("${compiler}" -dumpmachine)" ||
        return 1

    compiler_banner="$("${compiler}" --version)" ||
        return 1

    if [[ "${compiler_version}" != "${ARM_GNU_GCC_VERSION}" ]]; then
        log_warning "Unexpected GCC version: ${compiler_version}"
        return 1
    fi

    if [[ "${compiler_target}" != "${ARM_GNU_TARGET}" ]]; then
        log_warning "Unexpected compiler target: ${compiler_target}"
        return 1
    fi

    expected_release="${ARM_GNU_VERSION/.rel/.Rel}"

    if [[ "${compiler_banner}" != *"Arm GNU Toolchain ${expected_release}"* ]]; then
        log_warning "Unexpected ARM GNU Toolchain release"
        return 1
    fi

    return 0
}


# Installation metadata
write_installation_metadata()
{
    local toolchain_path="$1"

    {
        printf 'ARM_GNU_VERSION=%s\n' "${ARM_GNU_VERSION}"
        printf 'ARM_GNU_GCC_VERSION=%s\n' "${ARM_GNU_GCC_VERSION}"
        printf 'ARM_GNU_TARGET=%s\n' "${ARM_GNU_TARGET}"
        printf 'HOST_OS=%s\n' "${HOST_OS}"
        printf 'HOST_ARCH=%s\n' "${HOST_ARCH}"
        printf 'ARCHIVE=%s\n' "${ARCHIVE_NAME}"
        printf 'SHA256=%s\n' "${ARCHIVE_SHA256}"
        printf 'INSTALLED_AT=%s\n' "$(date -u +'%Y-%m-%dT%H:%M:%SZ')"

    } > "${toolchain_path}/.installation"
}


# Existing installation verification
is_toolchain_installed()
{
    [[ -d "${INSTALL_DIR}" ]] || return 1
    [[ -f "${METADATA_FILE}" ]] || return 1

    local expected_entries=(
        "ARM_GNU_VERSION=${ARM_GNU_VERSION}"
        "ARM_GNU_GCC_VERSION=${ARM_GNU_GCC_VERSION}"
        "ARM_GNU_TARGET=${ARM_GNU_TARGET}"
        "HOST_OS=${HOST_OS}"
        "HOST_ARCH=${HOST_ARCH}"
        "ARCHIVE=${ARCHIVE_NAME}"
        "SHA256=${ARCHIVE_SHA256}"
    )

    local entry

    for entry in "${expected_entries[@]}"; do
        grep -Fxq -- "${entry}" "${METADATA_FILE}" ||
            return 1
    done

    validate_toolchain_structure "${INSTALL_DIR}" ||
        return 1

    validate_compiler "${INSTALL_DIR}" ||
        return 1

    return 0
}


# Toolchain extraction
extract_toolchain()
{
    require_command tar
    require_command xz

    mkdir -p -- "${TOOLCHAINS_DIR}" ||
        die "Unable to create toolchains directory"

    TEMP_DIR="$(mktemp -d "${TOOLCHAINS_DIR}/.arm-gnu.XXXXXX")" ||
        die "Unable to create temporary extraction directory"

    log_info "Extracting ARM GNU Toolchain"

    tar \
        --extract \
        --xz \
        --file="${ARCHIVE_PATH}" \
        --directory="${TEMP_DIR}" \
        --strip-components=1 \
        --no-same-owner \
        --no-same-permissions ||
        die "Toolchain extraction failed"

    log_success "Archive extraction completed"
}


# Toolchain installation
install_toolchain()
{
    log_info "Validating extracted toolchain structure"

    validate_toolchain_structure "${TEMP_DIR}" ||
        die "Extracted toolchain structure is invalid"

    log_success "Toolchain structure validated"

    log_info "Validating compiler version and target"

    validate_compiler "${TEMP_DIR}" ||
        die "Compiler validation failed"

    log_success "Compiler version and target validated"

    write_installation_metadata "${TEMP_DIR}" ||
        die "Unable to write installation metadata"

    if [[ -e "${INSTALL_DIR}" || -L "${INSTALL_DIR}" ]]; then
        die "Installation directory already exists: ${INSTALL_DIR}"
    fi

    mv -T -- "${TEMP_DIR}" "${INSTALL_DIR}" ||
        die "Unable to move toolchain into installation directory"

    TEMP_DIR=""

    is_toolchain_installed ||
        die "Final toolchain installation verification failed"

    log_success "ARM GNU Toolchain installed successfully"
}


# Installation operation
setup_toolchain()
{
    log_info "Littlebot ARM GNU Toolchain setup"

    load_configuration
    detect_host
    select_distribution
    validate_local_paths

    if is_toolchain_installed; then
        log_success "ARM GNU Toolchain ${ARM_GNU_VERSION} is already installed"
        log_info "Installation directory: ${INSTALL_DIR}"

        return 0
    fi

    if [[ -e "${INSTALL_DIR}" || -L "${INSTALL_DIR}" ]]; then
        die "Existing toolchain is unverified or incompatible. Inspect or move ${INSTALL_DIR} before continuing."
    fi

    require_command tar
    require_command xz

    download_archive
    extract_toolchain
    install_toolchain

    log_success "Toolchain release: ${ARM_GNU_VERSION}"
    log_success "GCC version: ${ARM_GNU_GCC_VERSION}"
    log_success "Installation directory: ${INSTALL_DIR}"
}

# Verification operation
check_toolchain()
{
    log_info "Checking ARM GNU Toolchain installation"

    load_configuration
    detect_host
    select_distribution
    validate_local_paths

    [[ -d "${INSTALL_DIR}" ]] ||
        die "Toolchain is not installed. Run make setup-toolchain."

    [[ -f "${METADATA_FILE}" ]] ||
        die "Installation metadata not found"

    is_toolchain_installed ||
        die "Toolchain installation is invalid or incompatible"

    log_success "Toolchain structure validated"
    log_success "Installation metadata validated"
    log_success "Toolchain release: ${ARM_GNU_VERSION}"
    log_success "GCC version: ${ARM_GNU_GCC_VERSION}"
    log_success "Compiler target: ${ARM_GNU_TARGET}"
    log_success "Installation directory: ${INSTALL_DIR}"
}

# Toolchain removal operation
clean_toolchain()
{
    log_info "Removing ARM GNU Toolchain installation"

    validate_local_paths

    [[ "${INSTALL_DIR}" == \
       "${PROJECT_ROOT}/.tools/toolchains/arm-none-eabi" ]] ||
        die "Unexpected toolchain installation path"

    if [[ ! -e "${INSTALL_DIR}" ]]; then
        log_success "Toolchain is already removed"
        return 0
    fi

    [[ -d "${INSTALL_DIR}" ]] ||
        die "Toolchain installation path is not a directory"

    rm -rf -- "${INSTALL_DIR}" ||
        die "Unable to remove toolchain installation"

    [[ ! -e "${INSTALL_DIR}" && ! -L "${INSTALL_DIR}" ]] ||
        die "Toolchain removal verification failed"

    log_success "Toolchain removed successfully"
    log_info "Downloaded archives preserved in ${CACHE_DIR}"
}

# Download cache removal operation
clean_cache()
{
    log_info "Removing ARM GNU Toolchain download cache"

    validate_local_paths

    [[ "${CACHE_DIR}" == \
       "${PROJECT_ROOT}/.tools/downloads/arm-gnu" ]] ||
        die "Unexpected download cache path"

    if [[ ! -e "${CACHE_DIR}" ]]; then
        log_success "Download cache is already removed"
        return 0
    fi

    [[ -d "${CACHE_DIR}" ]] ||
        die "Download cache path is not a directory"

    rm -rf -- "${CACHE_DIR}" ||
        die "Unable to remove download cache"

    [[ ! -e "${CACHE_DIR}" && ! -L "${CACHE_DIR}" ]] ||
        die "Download cache removal verification failed"

    log_success "Download cache removed successfully"
    log_info "Installed toolchain preserved"
}

# Command-line help
show_usage()
{
    cat <<EOF
Usage: $(basename -- "$0") [OPTION]

Manage the local Littlebot ARM GNU Toolchain installation.

Options:
    --install       Download and install the toolchain (default)
    --check         Verify the installed toolchain
    --clean         Remove the extracted toolchain
    --clean-cache   Remove downloaded toolchain archives
    -h, --help      Display this help message

Supported hosts:
    Linux x86_64
    Linux aarch64

Examples:
    $0 --install
    $0 --check
    $0 --clean
    $0 --clean-cache
EOF
}

# Main entry point
main()
{
    local operation="${1:---install}"

    if [[ "$#" -gt 1 ]]; then
        show_usage >&2
        die "Too many arguments"
    fi

    case "${operation}" in
        -h|--help)
            show_usage
            return 0
            ;;

        --install)
            check_execution_environment
            setup_toolchain
            ;;

        --check)
            check_execution_environment
            check_toolchain
            ;;

        --clean)
            check_execution_environment
            clean_toolchain
            ;;

        --clean-cache)
            check_execution_environment
            clean_cache
            ;;

        *)
            show_usage >&2
            die "Unknown operation: ${operation}"
            ;;
    esac
}

main "$@"
