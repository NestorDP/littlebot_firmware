#!/usr/bin/env bash

# =============================================================================
# Littlebot Firmware
# TivaWare SDK installation script
#
# Installs a locally supplied Texas Instruments TivaWare SDK archive.
# This script does not download or redistribute proprietary TI software.
# =============================================================================

set -Eeuo pipefail

# Restrict permissions on newly created files and directories.
umask 077

# Directory configuration
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "${SCRIPT_DIR}/../.." && pwd)"

CONFIG_FILE="${PROJECT_ROOT}/tools/config/versions.env"

THIRD_PARTY_DIR="${PROJECT_ROOT}/third_party"
ARCHIVE_DIR="${THIRD_PARTY_DIR}/tivaware"

TOOLS_DIR="${PROJECT_ROOT}/.tools"
SDK_DIR="${TOOLS_DIR}/sdk"
INSTALL_DIR="${SDK_DIR}/tivaware"

METADATA_FILE="${INSTALL_DIR}/.installation"

TEMP_DIR=""
EXTRACTOR=""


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


# Temporary directory cleanup
cleanup()
{
    if [[ -n "${TEMP_DIR}" && -d "${TEMP_DIR}" ]]; then
        rm -rf -- "${TEMP_DIR}"
    fi
}

trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM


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

    [[ -n "${TIVAWARE_VERSION:-}" ]] ||
        die "TIVAWARE_VERSION is not defined"

    [[ -n "${TIVAWARE_ARCHIVE:-}" ]] ||
        die "TIVAWARE_ARCHIVE is not defined"

    [[ -n "${TIVAWARE_SHA256:-}" ]] ||
        die "TIVAWARE_SHA256 is not defined"

    [[ "${TIVAWARE_VERSION}" =~ ^[0-9]+(\.[0-9]+)+$ ]] ||
        die "Invalid TivaWare version"

    [[ "${TIVAWARE_ARCHIVE}" =~ ^[a-zA-Z0-9._-]+$ ]] ||
        die "Invalid installer filename"

    [[ "${TIVAWARE_ARCHIVE}" != "." &&
       "${TIVAWARE_ARCHIVE}" != ".." ]] ||
        die "Invalid installer filename"

    [[ "${TIVAWARE_SHA256}" =~ ^[a-fA-F0-9]{64}$ ]] ||
        die "Invalid TivaWare SHA256 checksum"

    TIVAWARE_SHA256="${TIVAWARE_SHA256,,}"

    ARCHIVE_PATH="${ARCHIVE_DIR}/${TIVAWARE_ARCHIVE}"

    log_success "Required TivaWare version: ${TIVAWARE_VERSION}"
}


# Installer validation
check_archive()
{
    log_info "Checking TivaWare installer"

    if [[ ! -f "${ARCHIVE_PATH}" ]]; then
        log_error "TivaWare installer not found"
        log_error "Expected location: ${ARCHIVE_PATH}"

        printf '\n' >&2
        printf 'Download TivaWare %s from Texas Instruments.\n' \
            "${TIVAWARE_VERSION}" >&2
        printf 'Accept the applicable license agreement and place\n' >&2
        printf 'the original installer in:\n%s\n' \
            "${ARCHIVE_DIR}" >&2

        exit 1
    fi

    [[ -r "${ARCHIVE_PATH}" ]] ||
        die "Installer is not readable: ${ARCHIVE_PATH}"

    log_success "Installer found"
}

verify_checksum()
{
    command -v sha256sum >/dev/null 2>&1 ||
      die "Required utility not found: sha256sum"

    local actual_checksum

    log_info "Validating installer SHA256 checksum"

    actual_checksum="$(sha256sum -- "${ARCHIVE_PATH}")" ||
        die "Unable to calculate installer checksum"

    actual_checksum="${actual_checksum%% *}"

    if [[ "${actual_checksum}" != "${TIVAWARE_SHA256}" ]]; then
        log_error "Installer checksum mismatch"
        log_error "Expected: ${TIVAWARE_SHA256}"
        log_error "Actual:   ${actual_checksum}"

        die "Installer integrity verification failed"
    fi

    log_success "Installer checksum verified"
}


# SDK structure validation
validate_sdk_structure()
{
    local sdk_path="$1"
    local required_file

    local required_files=(
        "driverlib/gpio.h"
        "driverlib/uart.h"
        "driverlib/pwm.h"
        "driverlib/qei.h"
        "driverlib/gcc/libdriver.a"
        "inc/hw_memmap.h"
        "inc/hw_types.h"
        "utils/uartstdio.c"
        "utils/uartstdio.h"
    )

    [[ -d "${sdk_path}" ]] || return 1

    for required_file in "${required_files[@]}"; do
        if [[ ! -f "${sdk_path}/${required_file}" ||
              ! -r "${sdk_path}/${required_file}" ||
              ! -s "${sdk_path}/${required_file}" ]]; then

            log_warning "Missing or invalid SDK file: ${required_file}"
            return 1
        fi
    done

    return 0
}


# Installation metadata
write_installation_metadata()
{
    local sdk_path="$1"

    {
        printf 'TIVAWARE_VERSION=%s\n' "${TIVAWARE_VERSION}"
        printf 'TIVAWARE_ARCHIVE=%s\n' "${TIVAWARE_ARCHIVE}"
        printf 'TIVAWARE_SHA256=%s\n' "${TIVAWARE_SHA256}"
        printf 'INSTALLED_AT=%s\n' "$(date -u +'%Y-%m-%dT%H:%M:%SZ')"
    } > "${sdk_path}/.installation"
}


# Existing installation verification
is_sdk_installed()
{
    [[ -d "${INSTALL_DIR}" ]] || return 1
    [[ -f "${METADATA_FILE}" ]] || return 1

    grep -Fxq \
        "TIVAWARE_VERSION=${TIVAWARE_VERSION}" \
        "${METADATA_FILE}" || return 1

    grep -Fxq \
        "TIVAWARE_ARCHIVE=${TIVAWARE_ARCHIVE}" \
        "${METADATA_FILE}" || return 1

    grep -Fxq \
        "TIVAWARE_SHA256=${TIVAWARE_SHA256}" \
        "${METADATA_FILE}" || return 1

    validate_sdk_structure "${INSTALL_DIR}" || return 1

    return 0
}


# Extraction utility verification
check_extraction_utility()
{
    log_info "Checking extraction utility"

    if command -v 7z >/dev/null 2>&1; then
        EXTRACTOR="7z"

    elif command -v 7zz >/dev/null 2>&1; then
        EXTRACTOR="7zz"

    else
        log_error "No supported extraction utility found"
        log_error "Install 7-Zip before continuing"

        printf '\nUbuntu/Debian example:\n' >&2
        printf '  sudo apt install p7zip-full\n' >&2

        exit 1
    fi

    log_success "Extraction utility: ${EXTRACTOR}"
}


# SDK extraction
extract_sdk()
{
    log_info "Preparing temporary extraction directory"

    mkdir -p -- "${SDK_DIR}" ||
        die "Unable to create SDK directory"

    TEMP_DIR="$(mktemp -d "${SDK_DIR}/.tivaware.XXXXXX")" ||
        die "Unable to create temporary directory"

    log_info "Extracting TivaWare SDK"

    "${EXTRACTOR}" x \
        "${ARCHIVE_PATH}" \
        "-o${TEMP_DIR}" \
        -y ||
        die "TivaWare extraction failed"

    log_success "Archive extraction completed"
}


# SDK installation
install_sdk()
{
    log_info "Validating extracted SDK structure"

    validate_sdk_structure "${TEMP_DIR}" ||
        die "Extracted archive does not contain the expected SDK structure"

    log_success "SDK structure validated"

    write_installation_metadata "${TEMP_DIR}" ||
        die "Unable to write installation metadata"

    # Never silently delete or overwrite an existing installation.
    if [[ -e "${INSTALL_DIR}" || -L "${INSTALL_DIR}" ]]; then
        die "Installation directory already exists: ${INSTALL_DIR}. Inspect or move it before reinstalling."
    fi

    log_info "Installing TivaWare SDK"

    mv -T -- "${TEMP_DIR}" "${INSTALL_DIR}" ||
        die "Unable to move SDK into installation directory"

    TEMP_DIR=""

    is_sdk_installed ||
        die "Final SDK installation verification failed"

    log_success "TivaWare SDK installed successfully"
}


# TivaWare installation operation
install_tivaware()
{
    log_info "Littlebot TivaWare SDK setup"

    load_configuration
    check_archive
    verify_checksum

    if is_sdk_installed; then
        log_success \
            "TivaWare ${TIVAWARE_VERSION} is already installed"

        log_info "Installation directory: ${INSTALL_DIR}"

        return 0
    fi

    if [[ -e "${INSTALL_DIR}" || -L "${INSTALL_DIR}" ]]; then
        die "Existing SDK installation is unverified or incompatible. Inspect or move ${INSTALL_DIR} before continuing."
    fi

    check_extraction_utility
    extract_sdk
    install_sdk

    log_success "TivaWare version: ${TIVAWARE_VERSION}"
    log_success "Installation directory: ${INSTALL_DIR}"
}


# TivaWare verification operation
check_tivaware()
{
    log_info "Checking TivaWare SDK installation"

    load_configuration

    [[ -d "${INSTALL_DIR}" ]] ||
        die "TivaWare SDK is not installed. Run make setup-tivaware."

    [[ -f "${METADATA_FILE}" ]] ||
        die "Installation metadata not found: ${METADATA_FILE}"

    is_sdk_installed ||
        die "TivaWare SDK installation is invalid or incompatible"

    log_success "TivaWare SDK structure validated"
    log_success "TivaWare version: ${TIVAWARE_VERSION}"
    log_success "Installer checksum metadata validated"
    log_success "Installation directory: ${INSTALL_DIR}"
}


# TivaWare removal operation
clean_tivaware()
{
    log_info "Removing TivaWare SDK installation"

    # Protect against unexpected installation paths.
    [[ "${INSTALL_DIR}" == \
       "${PROJECT_ROOT}/.tools/sdk/tivaware" ]] ||
        die "Unexpected SDK installation path"

    # Refuse symbolic links.
    [[ ! -L "${TOOLS_DIR}" &&
       ! -L "${SDK_DIR}" &&
       ! -L "${INSTALL_DIR}" ]] ||
        die "Refusing to remove SDK through symbolic links"

    if [[ ! -e "${INSTALL_DIR}" ]]; then
        log_success "TivaWare SDK is already removed"
        return 0
    fi

    [[ -d "${INSTALL_DIR}" ]] ||
        die "SDK installation path is not a directory"

    rm -rf -- "${INSTALL_DIR}" ||
        die "Unable to remove TivaWare SDK"

    [[ ! -e "${INSTALL_DIR}" &&
       ! -L "${INSTALL_DIR}" ]] ||
        die "SDK removal verification failed"

    log_success "TivaWare SDK removed successfully"
    log_info "Original installer preserved in ${ARCHIVE_DIR}"
}


# Command-line help
show_usage()
{
    cat <<EOF
Usage: $(basename -- "$0") [OPTION]

Manage the local Littlebot TivaWare SDK installation.

Options:
    --install    Validate and install the SDK (default)
    --check      Verify the installed SDK
    --clean      Remove the extracted SDK
    -h, --help   Display this help message

Examples:
    $0 --install
    $0 --check
    $0 --clean
EOF
}


# Execution environment validation
check_execution_environment()
{
    if [[ "${EUID}" -eq 0 ]]; then
        die "Do not execute this script as root or using sudo"
    fi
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
            install_tivaware
            ;;

        --check)
            check_execution_environment
            check_tivaware
            ;;

        --clean)
            check_execution_environment
            clean_tivaware
            ;;

        *)
            show_usage >&2
            die "Unknown operation: ${operation}"
            ;;
    esac
}

main "$@"
