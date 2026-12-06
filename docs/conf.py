from pathlib import Path

# Documentation directory
DOCS_DIR = Path(__file__).resolve().parent

# Project information
project = "Littlebot Firmware"
author  = "Littlebot Project"
release = "0.1"

# Sphinx extensions
extensions = [
    "breathe",
]

# Breathe configuration
breathe_projects = {
    "littlebot_firmware": str(DOCS_DIR / "xml"),
}

# Map C source files and headers to the Sphinx C domain.
breathe_domain_by_extension = {
    "c": "c",
    "h": "c",
}

breathe_default_project = "littlebot_firmware"

# Sphinx configuration
exclude_patterns = [
    "_build",
    "html",
    "xml",
    "latex",
    "man",
    "rtf",
]

html_theme = "sphinx_rtd_theme"