#!/usr/bin/env bash

set -Eeuo pipefail
umask 022

# Project configuration
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "${SCRIPT_DIR}/../.." && pwd)"

CONFIG_FILE="${PROJECT_ROOT}/tools/config/versions.env"

TOOLS_DIR="${PROJECT_ROOT}/.tools"
DOWNLOADS_DIR="${TOOLS_DIR}/downloads"
CACHE_DIR="${DOWNLOADS_DIR}/lm4tools"

LM4TOOLS_DIR="${TOOLS_DIR}/lm4tools"
BIN_DIR="${LM4TOOLS_DIR}/bin"
METADATA_DIR="${LM4TOOLS_DIR}"

INSTALL_FILE="${BIN_DIR}/lm4flash"
METADATA_FILE="${METADATA_DIR}/.installation"

TEMP_DIR=""
TEMP_CACHE=""

HOST_OS=""
HOST_ARCH=""

HOST_COMPILER="${HOST_CC:-gcc}"


# Logging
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
    printf '[WARN] %s\n' "$*" >&2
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


# Temporary resource management
cleanup()
{
    if [[ -n "${TEMP_DIR}" && -d "${TEMP_DIR}" ]]; then
        rm -rf -- "${TEMP_DIR}"
    fi

    if [[ -n "${TEMP_CACHE}" && -d "${TEMP_CACHE}" ]]; then
        rm -rf -- "${TEMP_CACHE}"
    fi
}

trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM


# Execution environment
check_execution_environment()
{
    if (( EUID == 0 )); then
        die "Do not execute this script as root."
    fi
}

require_command()
{
    local command_name="$1"

    command -v "${command_name}" >/dev/null 2>&1 ||
        die "Required command not found: ${command_name}"
}


# Configuration management
load_configuration()
{
    log_info "Loading dependency configuration"

    [[ -f "${CONFIG_FILE}" && -r "${CONFIG_FILE}" ]] ||
        die "Configuration file not found: ${CONFIG_FILE}"

    # shellcheck source=../config/versions.env
    source "${CONFIG_FILE}"

    [[ -n "${LM4FLASH_VERSION:-}" ]] ||
        die "LM4FLASH_VERSION is not configured."

    [[ -n "${LM4FLASH_REPOSITORY:-}" ]] ||
        die "LM4FLASH_REPOSITORY is not configured."

    [[ -n "${LM4FLASH_TAG:-}" ]] ||
        die "LM4FLASH_TAG is not configured."

    [[ -n "${LM4FLASH_COMMIT:-}" ]] ||
        die "LM4FLASH_COMMIT is not configured."

    [[ "${LM4FLASH_VERSION}" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] ||
        die "Invalid lm4flash version."

    [[ "${LM4FLASH_TAG}" == "v${LM4FLASH_VERSION}" ]] ||
        die "lm4flash tag does not match configured version."

    [[ "${LM4FLASH_REPOSITORY}" == https://github.com/utzig/lm4tools.git ]] ||
        die "Unexpected lm4flash upstream repository."

    [[ "${LM4FLASH_COMMIT}" =~ ^[0-9a-f]{40}$ ]] ||
        die "Invalid lm4flash commit SHA."

    log_success "Required release: ${LM4FLASH_VERSION}"
    log_success "Required tag: ${LM4FLASH_TAG}"
    log_success "Required commit: ${LM4FLASH_COMMIT}"
}


# Host platform detection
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


# Local path validation
validate_local_paths()
{
    local path

    for path in \
        "${TOOLS_DIR}" \
        "${DOWNLOADS_DIR}" \
        "${CACHE_DIR}" \
        "${BIN_DIR}" \
        "${METADATA_DIR}" \
        "${INSTALL_FILE}" \
        "${METADATA_FILE}"
    do
        [[ ! -L "${path}" ]] ||
            die "Symbolic links are not allowed: ${path}"
    done
}


# Dependency verification
check_build_dependencies()
{
    log_info "Checking native build dependencies"

    local dependency

    for dependency in \
        "${HOST_COMPILER}" \
        git \
        make \
        pkg-config \
        tar \
        install \
        mktemp \
        readelf \
        ldd \
        sha256sum
    do
        require_command "${dependency}"
    done

    log_success "Required build utilities available"

    log_info "Checking libusb development files"

    if ! pkg-config --exists libusb-1.0; then
        log_error "libusb-1.0 development files not found."
        log_info "On Debian or Ubuntu, install:"
        log_info "sudo apt install libusb-1.0-0-dev"
        exit 1
    fi

    log_success "libusb version: $(pkg-config --modversion libusb-1.0)"

    log_info "Validating native compiler target"

    local compiler_target

    compiler_target="$("${HOST_COMPILER}" -dumpmachine)" ||
        die "Unable to query native compiler target."

    case "${HOST_ARCH}:${compiler_target}" in
        x86_64:x86_64*-linux*|aarch64:aarch64*-linux*)
            ;;
        *)
            die "Compiler target is incompatible with host: ${compiler_target}"
            ;;
    esac

    log_success "Native compiler target: ${compiler_target}"
}


# Source repository validation
validate_source_repository()
{
    local repository="$1"
    local remote_url
    local resolved_commit

    [[ -d "${repository}/.git" ]] || return 1

    remote_url="$(
        git -C "${repository}" remote get-url origin 2>/dev/null
    )" || return 1

    [[ "${remote_url}" == "${LM4FLASH_REPOSITORY}" ]] ||
        return 1

    resolved_commit="$(
        git -C "${repository}" rev-parse \
            "${LM4FLASH_COMMIT}^{commit}" 2>/dev/null
    )" || return 1

    [[ "${resolved_commit}" == "${LM4FLASH_COMMIT}" ]] ||
        return 1

    resolved_commit="$(
        git -C "${repository}" rev-parse \
            "refs/tags/${LM4FLASH_TAG}^{commit}" 2>/dev/null
    )" || return 1

    [[ "${resolved_commit}" == "${LM4FLASH_COMMIT}" ]] ||
        return 1

    git -C "${repository}" cat-file -e \
        "${LM4FLASH_COMMIT}:lm4flash/Makefile" 2>/dev/null ||
        return 1

    git -C "${repository}" cat-file -e \
        "${LM4FLASH_COMMIT}:lm4flash/lm4flash.c" 2>/dev/null ||
        return 1

    git -C "${repository}" fsck --full --no-dangling \
        >/dev/null 2>&1 ||
        return 1

    return 0
}


# Source acquisition
obtain_source()
{
    log_info "Checking cached source repository"

    mkdir -p -- "${DOWNLOADS_DIR}"

    if validate_source_repository "${CACHE_DIR}"; then
        log_success "Cached source revision verified"
        return
    fi

    if [[ -e "${CACHE_DIR}" ]]; then
        die "Invalid source cache. Execute make clean-lm4flash-cache."
    fi

    log_info "Downloading lm4tools source repository"

    TEMP_CACHE="$(mktemp -d "${DOWNLOADS_DIR}/.lm4tools.XXXXXX")"

    git clone \
        --no-checkout \
        "${LM4FLASH_REPOSITORY}" \
        "${TEMP_CACHE}" ||
        die "Unable to clone lm4tools repository."

    log_info "Validating downloaded source revision"

    validate_source_repository "${TEMP_CACHE}" ||
        die "Downloaded source revision validation failed."

    mv -T -- "${TEMP_CACHE}" "${CACHE_DIR}" ||
        die "Unable to publish source cache."

    TEMP_CACHE=""

    log_success "Source repository downloaded and verified"
}


# Temporary build preparation
prepare_build_directory()
{
    log_info "Preparing temporary build directory"

    mkdir -p -- "${TOOLS_DIR}"

    TEMP_DIR="$(mktemp -d "${TOOLS_DIR}/.lm4flash-build.XXXXXX")"

    mkdir -p -- \
        "${TEMP_DIR}/source" \
        "${TEMP_DIR}/stage"

    git -C "${CACHE_DIR}" archive \
        --format=tar \
        "${LM4FLASH_COMMIT}" |
        tar -xf - -C "${TEMP_DIR}/source" ||
        die "Unable to extract pinned source revision."

    [[ -f "${TEMP_DIR}/source/lm4flash/Makefile" ]] ||
        die "Upstream Makefile not found."

    [[ -f "${TEMP_DIR}/source/lm4flash/lm4flash.c" ]] ||
        die "Upstream source file not found."

    log_success "Temporary build directory prepared"
}


# Native compilation
build_lm4flash()
{
    log_info "Building lm4flash using native compiler"

    # Prevent inherited firmware build variables from
    # interfering with the native host compilation.
    env \
        -u MAKEFLAGS \
        -u MFLAGS \
        -u MAKEOVERRIDES \
        -u CFLAGS \
        -u CPPFLAGS \
        -u LDFLAGS \
        -u CROSS_COMPILE \
        make \
        -C "${TEMP_DIR}/source/lm4flash" \
        release \
        CC="${HOST_COMPILER}" ||
        die "lm4flash compilation failed."

    [[ -x "${TEMP_DIR}/source/lm4flash/lm4flash" ]] ||
        die "Compiled executable not found."

    log_success "lm4flash compilation completed"
}


# Staged installation
stage_lm4flash()
{
    log_info "Installing lm4flash into staging directory"

    env \
        -u MAKEFLAGS \
        -u MFLAGS \
        -u MAKEOVERRIDES \
        -u CFLAGS \
        -u CPPFLAGS \
        -u LDFLAGS \
        -u CROSS_COMPILE \
        make \
        -C "${TEMP_DIR}/source/lm4flash" \
        install \
        CC="${HOST_COMPILER}" \
        PREFIX="${TEMP_DIR}/stage" ||
        die "Staged installation failed."

    [[ -x "${TEMP_DIR}/stage/bin/lm4flash" ]] ||
        die "Staged executable not found."

    log_success "Staged installation completed"
}


# Executable validation
validate_executable()
{
    local executable="$1"
    local elf_header
    local dependencies

    [[ -f "${executable}" ]] || return 1
    [[ -x "${executable}" ]] || return 1
    [[ ! -L "${executable}" ]] || return 1

    elf_header="$(
        LC_ALL=C readelf -h "${executable}" 2>/dev/null
    )" || return 1

    grep -Eq 'Class:[[:space:]]+ELF64' \
        <<< "${elf_header}" || return 1

    case "${HOST_ARCH}" in
        x86_64)
            grep -Eq \
                'Machine:.*X86-64' \
                <<< "${elf_header}" || return 1
            ;;
        aarch64)
            grep -Eq \
                'Machine:.*AArch64' \
                <<< "${elf_header}" || return 1
            ;;
        *)
            return 1
            ;;
    esac

    dependencies="$(
        LC_ALL=C ldd "${executable}" 2>&1
    )" || return 1

    if grep -Fq "not found" <<< "${dependencies}"; then
        log_error "Missing runtime library dependencies."
        printf '%s\n' "${dependencies}" >&2
        return 1
    fi

    grep -Fq "libusb-1.0.so" \
        <<< "${dependencies}" || return 1

    return 0
}


# Installation metadata
calculate_checksum()
{
    local file="$1"
    local checksum_output

    checksum_output="$(sha256sum -- "${file}")" ||
        return 1

    printf '%s\n' "${checksum_output%% *}"
}

write_installation_metadata()
{
    local executable="$1"
    local metadata="$2"

    local executable_checksum
    local compiler_version
    local libusb_version
    local installed_at

    executable_checksum="$(calculate_checksum "${executable}")" ||
        die "Unable to calculate executable checksum."

    compiler_version="$("${HOST_COMPILER}" -dumpfullversion)" ||
        die "Unable to determine compiler version."

    libusb_version="$(pkg-config --modversion libusb-1.0)" ||
        die "Unable to determine libusb version."

    installed_at="$(date -u '+%Y-%m-%dT%H:%M:%SZ')"

    {
        printf 'LM4FLASH_VERSION=%s\n' "${LM4FLASH_VERSION}"
        printf 'LM4FLASH_TAG=%s\n' "${LM4FLASH_TAG}"
        printf 'LM4FLASH_COMMIT=%s\n' "${LM4FLASH_COMMIT}"
        printf 'HOST_OS=%s\n' "${HOST_OS}"
        printf 'HOST_ARCH=%s\n' "${HOST_ARCH}"
        printf 'HOST_COMPILER=%s\n' "${HOST_COMPILER}"
        printf 'HOST_COMPILER_VERSION=%s\n' "${compiler_version}"
        printf 'LIBUSB_VERSION=%s\n' "${libusb_version}"
        printf 'EXECUTABLE_SHA256=%s\n' "${executable_checksum}"
        printf 'INSTALLED_AT=%s\n' "${installed_at}"
    } > "${metadata}" ||
        die "Unable to write installation metadata."
}


# Installation verification
is_lm4flash_installed()
{
    local executable_checksum

    [[ -f "${METADATA_FILE}" ]] || return 1
    [[ ! -L "${METADATA_FILE}" ]] || return 1

    validate_executable "${INSTALL_FILE}" ||
        return 1

    grep -Fxq \
        "LM4FLASH_VERSION=${LM4FLASH_VERSION}" \
        "${METADATA_FILE}" || return 1

    grep -Fxq \
        "LM4FLASH_TAG=${LM4FLASH_TAG}" \
        "${METADATA_FILE}" || return 1

    grep -Fxq \
        "LM4FLASH_COMMIT=${LM4FLASH_COMMIT}" \
        "${METADATA_FILE}" || return 1

    grep -Fxq \
        "HOST_OS=${HOST_OS}" \
        "${METADATA_FILE}" || return 1

    grep -Fxq \
        "HOST_ARCH=${HOST_ARCH}" \
        "${METADATA_FILE}" || return 1

    executable_checksum="$(calculate_checksum "${INSTALL_FILE}")" ||
        return 1

    grep -Fxq \
        "EXECUTABLE_SHA256=${executable_checksum}" \
        "${METADATA_FILE}" || return 1

    return 0
}


# Final installation
install_lm4flash()
{
    local staged_executable="${TEMP_DIR}/stage/bin/lm4flash"
    local staged_metadata="${TEMP_DIR}/lm4flash.installation"

    log_info "Validating staged executable"

    validate_executable "${staged_executable}" ||
        die "Staged executable validation failed."

    log_success "Executable architecture and runtime dependencies validated"

    write_installation_metadata \
        "${staged_executable}" \
        "${staged_metadata}"

    mkdir -p -- "${BIN_DIR}" "${METADATA_DIR}"

    validate_local_paths

    if [[ -e "${INSTALL_FILE}" || -e "${METADATA_FILE}" ]]; then
        die "Existing installation detected. Remove it before reinstalling."
    fi

    log_info "Publishing lm4flash installation"

    mv -T -- "${staged_executable}" "${INSTALL_FILE}" ||
        die "Unable to install lm4flash executable."

    if ! mv -T -- "${staged_metadata}" "${METADATA_FILE}"; then
        rm -f -- "${INSTALL_FILE}"
        die "Unable to publish installation metadata."
    fi

    if ! is_lm4flash_installed; then
        rm -f -- "${INSTALL_FILE}" "${METADATA_FILE}"
        die "Final installation verification failed."
    fi

    log_success "lm4flash installed successfully"
    log_success "Release: ${LM4FLASH_VERSION}"
    log_success "Commit: ${LM4FLASH_COMMIT}"
    log_success "Executable: ${INSTALL_FILE}"
}


# Installation operation
setup_lm4flash()
{
    log_info "Littlebot lm4flash setup"

    load_configuration
    detect_host
    validate_local_paths

    require_command readelf
    require_command ldd
    require_command sha256sum

    if is_lm4flash_installed; then
        log_success "Required lm4flash version is already installed"
        return
    fi

    if [[ -e "${INSTALL_FILE}" || -e "${METADATA_FILE}" ]]; then
        die "Invalid or incompatible installation. Execute make clean-lm4flash."
    fi

    check_build_dependencies
    obtain_source
    prepare_build_directory
    build_lm4flash
    stage_lm4flash
    install_lm4flash
}


# Independent verification operation
check_lm4flash()
{
    log_info "Checking Littlebot lm4flash installation"

    load_configuration
    detect_host
    validate_local_paths

    require_command readelf
    require_command ldd
    require_command sha256sum

    is_lm4flash_installed ||
        die "lm4flash installation missing or invalid."

    log_success "lm4flash installation verified"
    log_success "Release: ${LM4FLASH_VERSION}"
    log_success "Commit: ${LM4FLASH_COMMIT}"
    log_success "Executable: ${INSTALL_FILE}"
}


# Installation removal
clean_lm4flash()
{
    log_info "Removing local lm4flash installation"

    validate_local_paths

    [[ "${INSTALL_FILE}" == "${PROJECT_ROOT}/.tools/lm4tools/bin/lm4flash" ]] ||
        die "Unsafe executable removal path."

    [[ "${METADATA_FILE}" == "${PROJECT_ROOT}/.tools/lm4tools/.installation" ]] ||
        die "Unsafe metadata removal path."

    rm -rf -- "${LM4TOOLS_DIR}" ||
        die "Unable to remove lm4flash installation."

    log_success "lm4flash installation removed"
    log_success "Cached source repository preserved"
}


# Source cache removal
clean_cache()
{
    log_info "Removing lm4flash source cache"

    validate_local_paths

    [[ "${CACHE_DIR}" == "${PROJECT_ROOT}/.tools/downloads/lm4tools" ]] ||
        die "Unsafe source cache removal path."

    if [[ -d "${CACHE_DIR}" ]]; then
        rm -rf -- "${CACHE_DIR}" ||
            die "Unable to remove source cache."
    elif [[ -e "${CACHE_DIR}" ]]; then
        die "Unexpected source cache file type."
    fi

    log_success "lm4flash source cache removed"
    log_success "Installed executable preserved"
}


# Command-line interface
show_usage()
{
    cat <<EOF
Usage: $(basename "$0") [OPTION]

Options:
    --install       Download, build and install lm4flash
    --check         Verify the installed executable
    --clean         Remove the installed executable
    --clean-cache   Remove cached source code
    -h, --help      Display this help message

Environment:
    HOST_CC         Native host compiler (default: gcc)

Default operation:
    --install
EOF
}

main()
{
    if (( $# > 1 )); then
        die "Too many arguments. Use --help."
    fi

    case "${1:---install}" in
        -h|--help)
            show_usage
            return
            ;;
    esac

    check_execution_environment

    case "${1:---install}" in
        --install)
            setup_lm4flash
            ;;
        --check)
            check_lm4flash
            ;;
        --clean)
            clean_lm4flash
            ;;
        --clean-cache)
            clean_cache
            ;;
        *)
            show_usage >&2
            die "Unsupported operation: $1"
            ;;
    esac
}

main "$@"
