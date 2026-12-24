#!/data/data/com.termux/files/usr/bin/bash

# ============================================================
# NEXVION README AUTOMATIC RELEASE UPDATER
# Created by: MD Mursalin
# ============================================================

set -Eeuo pipefail

# -------------------- RELEASE CONFIGURATION --------------------

README="README.md"

NEW_VERSION="1.6.2"
RELEASE_DATE="24 December 2026"

RELEASE_STATUS="Updated backend and server architecture with expanded command support and additional features."

RELEASE_SUMMARY="Update the Nexvion release documentation. Add the verified changes and features for this release here. Major backend and server architecture improvements, expanded command functionality, and new features to enhance Nexvion’s overall capabilities."

MAINTAINER="MD Saiyedul Mursalin"

ARCHITECTURES="aarch64 arm i686 x86_64"

# ---------------------------------------------------------------

if ! command -v python >/dev/null 2>&1; then
    echo "[ERROR] Python is not installed."
    exit 1
fi

if [[ ! -f "$README" ]]; then
    echo "[ERROR] README.md not found: $README"
    echo "[INFO] Run this script from the Nexvion project root."
    exit 1
fi

export README NEW_VERSION RELEASE_DATE RELEASE_STATUS
export RELEASE_SUMMARY MAINTAINER ARCHITECTURES

python - <<'PY'
import os
import re
import sys
import shutil
from datetime import datetime
from pathlib import Path

readme = Path(os.environ["README"])
new_version = os.environ["NEW_VERSION"].strip().lstrip("v")
release_date = os.environ["RELEASE_DATE"].strip()
release_status = os.environ["RELEASE_STATUS"].strip()
release_summary = os.environ["RELEASE_SUMMARY"].strip()
maintainer = os.environ["MAINTAINER"].strip()

architectures = os.environ["ARCHITECTURES"].split()
architectures = list(dict.fromkeys(architectures))

VERSION_PATTERN = r"\d+\.\d+\.\d+"

if not re.fullmatch(VERSION_PATTERN, new_version):
    sys.exit("[ERROR] NEW_VERSION must use format X.Y.Z")

if not architectures:
    sys.exit("[ERROR] ARCHITECTURES cannot be empty.")

if not release_date or not release_status or not release_summary:
    sys.exit("[ERROR] Release configuration contains an empty value.")

original = readme.read_text(encoding="utf-8")
content = original

def section_bounds(text, heading_pattern):
    match = re.search(
        heading_pattern,
        text,
        flags=re.MULTILINE | re.IGNORECASE
    )

    if not match:
        return None

    start = match.start()

    next_heading = re.search(
        r"^#{1,3}\s+",
        text[match.end():],
        flags=re.MULTILINE
    )

    end = match.end() + next_heading.start() if next_heading else len(text)

    return start, end

def update_section(text, heading_pattern, callback, required=True):
    bounds = section_bounds(text, heading_pattern)

    if bounds is None:
        if required:
            raise RuntimeError(
                f"Required README section not found: {heading_pattern}"
            )
        return text

    start, end = bounds
    section = text[start:end]
    updated = callback(section)

    return text[:start] + updated + text[end:]

def replace_version_in_section(section, pattern, replacement):
    return re.sub(pattern, replacement, section, flags=re.IGNORECASE)

def replace_or_add_line(section, pattern, new_line):
    if re.search(pattern, section, flags=re.MULTILINE | re.IGNORECASE):
        return re.sub(
            pattern,
            lambda _: new_line,
            section,
            count=1,
            flags=re.MULTILINE | re.IGNORECASE
        )

    return section.rstrip() + "\n\n" + new_line + "\n"

def update_first(pattern, replacement, text, description, required=True):
    updated, count = re.subn(
        pattern,
        replacement,
        text,
        count=1,
        flags=re.MULTILINE | re.IGNORECASE
    )

    if required and count != 1:
        raise RuntimeError(f"Could not update {description}.")

    return updated

# ---------------------------------------------------------------
# 1. DETECT CURRENT DOCUMENTED RELEASE
# ---------------------------------------------------------------

header_match = re.search(
    rf"Release documented:\s*v?({VERSION_PATTERN})",
    content,
    flags=re.IGNORECASE
)

if not header_match:
    raise RuntimeError(
        "Could not detect current release from README HTML comment."
    )

old_version = header_match.group(1)

if old_version == new_version:
    print(f"[INFO] README already documents v{new_version}.")
    print("[INFO] Refreshing release information.")

print(f"[INFO] Previous documented version: v{old_version}")
print(f"[INFO] New documented version: v{new_version}")

# ---------------------------------------------------------------
# 2. UPDATE README HEADER
# ---------------------------------------------------------------

content = update_first(
    r"(Release documented:\s*)v?" + VERSION_PATTERN,
    lambda m: m.group(1) + "v" + new_version,
    content,
    "README release comment"
)

content = update_first(
    r"(Latest development release documented here:\s*\*\*)v?"
    + VERSION_PATTERN
    + r"(\*\*)",
    lambda m: m.group(1) + "v" + new_version + m.group(2),
    content,
    "README introduction"
)

# ---------------------------------------------------------------
# 3. UPDATE TABLE OF CONTENTS
# ---------------------------------------------------------------

def update_toc(section):
    section = re.sub(
        r"v" + VERSION_PATTERN + r" Multi-Architecture Milestone",
        f"v{new_version} Multi-Architecture Milestone",
        section,
        flags=re.IGNORECASE
    )
    return section

content = update_section(
    content,
    r"^##\s+Table of Contents",
    update_toc,
    required=False
)

# ---------------------------------------------------------------
# 4. UPDATE CURRENT MILESTONE SECTION
# ---------------------------------------------------------------

def update_milestone(section):
    section = re.sub(
        r"v" + VERSION_PATTERN,
        f"v{new_version}",
        section,
        flags=re.IGNORECASE
    )

    section = re.sub(
        r"nexvion_" + VERSION_PATTERN + r"_",
        f"nexvion_{new_version}_",
        section,
        flags=re.IGNORECASE
    )

    summary_line = f"\n\n**Release summary:** {release_summary}\n"
    status_line = f"\n**Release status:** {release_status}\n"
    date_line = f"\n**Release date:** {release_date}\n"

    for label, line in [
        ("Release summary", summary_line),
        ("Release status", status_line),
        ("Release date", date_line),
    ]:
        pattern = rf"^\*\*{label}:\*\*.*$"
        if re.search(pattern, section, flags=re.MULTILINE | re.IGNORECASE):
            section = re.sub(
                pattern,
                line.strip(),
                section,
                count=1,
                flags=re.MULTILINE | re.IGNORECASE
            )
        else:
            section = section.rstrip() + line

    return section

content = update_section(
    content,
    r"^##\s+5\.\s+v" + VERSION_PATTERN + r"\s+Multi-Architecture Milestone",
    update_milestone
)

# ---------------------------------------------------------------
# 5. UPDATE CURRENT PROJECT STATUS
# ---------------------------------------------------------------

def update_project_status(section):
    line = (
        f"- Current documented release: v{new_version} "
        f"({release_date}). Status: {release_status}"
    )

    return replace_or_add_line(
        section,
        r"^\s*-\s*Current documented release:.*$",
        line
    )

content = update_section(
    content,
    r"^##\s+1\.\s+",
    update_project_status
)

# ---------------------------------------------------------------
# 6. UPDATE ARCHITECTURE RELEASE REFERENCES
# ---------------------------------------------------------------

def update_architecture_section(section):
    section = re.sub(
        r"(The )v" + VERSION_PATTERN + r"( release includes)",
        lambda m: m.group(1) + f"v{new_version}" + m.group(2),
        section,
        flags=re.IGNORECASE
    )
    return section

content = update_section(
    content,
    r"^##\s+6\.\s+",
    update_architecture_section,
    required=False
)

# ---------------------------------------------------------------
# 7. UPDATE EXPECTED VERSION REFERENCES
# ---------------------------------------------------------------

def update_expected_version(section):
    section = re.sub(
        r"(Expected version:\s*)v?" + VERSION_PATTERN,
        lambda m: m.group(1) + "v" + new_version,
        section,
        flags=re.IGNORECASE
    )
    return section

content = update_section(
    content,
    r"^##\s+8\.",
    update_expected_version,
    required=False
)

content = update_section(
    content,
    r"^##\s+15\.",
    update_expected_version,
    required=False
)

# ---------------------------------------------------------------
# 8. UPDATE PACKAGE LIST SECTION
# ---------------------------------------------------------------

def update_package_section(section):
    section = re.sub(
        r"^###\s+11\.3.*$",
        "### 11.3 Current release packages",
        section,
        count=1,
        flags=re.MULTILINE
    )

    package_lines = "\n".join(
        f"- `nexvion_{new_version}_{arch}.deb`"
        for arch in architectures
    )

    section = re.sub(
        r"(?<=\n)(?:- `nexvion_.*?\.deb`\n?)+",
        package_lines + "\n",
        section,
        count=1
    )

    section = re.sub(
        r"(Version:\s*)" + VERSION_PATTERN,
        lambda m: m.group(1) + new_version,
        section,
        flags=re.IGNORECASE
    )

    return section

content = update_section(
    content,
    r"^###\s+11\.3\b",
    update_package_section
)

content = update_section(
    content,
    r"^###\s+11\.4\b",
    lambda s: re.sub(
        r"(Version:\s*)" + VERSION_PATTERN,
        lambda m: m.group(1) + new_version,
        s,
        flags=re.IGNORECASE
    ),
    required=False
)

# ---------------------------------------------------------------
# 9. UPDATE CURRENT REPOSITORY TREE ONLY
# ---------------------------------------------------------------

def update_repository_tree(section):
    for arch in architectures:
        section = re.sub(
            r"nexvion_" + VERSION_PATTERN + "_" + re.escape(arch) + r"\.deb",
            f"nexvion_{new_version}_{arch}.deb",
            section,
            flags=re.IGNORECASE
        )

    return section

content = update_section(
    content,
    r"^##\s+12\.",
    update_repository_tree,
    required=False
)

# ---------------------------------------------------------------
# 10. UPDATE TEST STATUS
# ---------------------------------------------------------------

def update_test_status(section):
    line = (
        f"- Current release v{new_version} status: {release_status}"
    )

    return replace_or_add_line(
        section,
        r"^\s*-\s*Current release v" + VERSION_PATTERN + r" status:.*$",
        line
    )

content = update_section(
    content,
    r"^##\s+18\.",
    update_test_status,
    required=False
)

# ---------------------------------------------------------------
# 11. UPDATE ENTERPRISE READINESS REFERENCE
# ---------------------------------------------------------------

def update_readiness(section):
    section = re.sub(
        r"v" + VERSION_PATTERN + r" should not be described",
        f"v{new_version} should not be described",
        section,
        flags=re.IGNORECASE
    )
    return section

content = update_section(
    content,
    r"^##\s+23\.",
    update_readiness,
    required=False
)

# ---------------------------------------------------------------
# 12. UPDATE APPENDIX G
# ---------------------------------------------------------------

def update_appendix_g(section):
    return re.sub(
        r"(\|\s*Release\s*\|\s*)v?" + VERSION_PATTERN + r"(\s*\|)",
        lambda m: m.group(1) + "v" + new_version + m.group(2),
        section,
        flags=re.IGNORECASE
    )

content = update_section(
    content,
    r"^##\s+Appendix G\b",
    update_appendix_g,
    required=False
)

# ---------------------------------------------------------------
# 13. UPDATE APPENDIX K
# ---------------------------------------------------------------

def update_appendix_k(section):
    section = re.sub(
        r"v" + VERSION_PATTERN + r" targets four architectures",
        f"v{new_version} targets {len(architectures)} architectures",
        section,
        flags=re.IGNORECASE
    )
    return section

content = update_section(
    content,
    r"^##\s+Appendix K\b",
    update_appendix_k,
    required=False
)

# ---------------------------------------------------------------
# 14. UPDATE FAQ CURRENT RELEASE ANSWER
# ---------------------------------------------------------------

def update_faq(section):
    return re.sub(
        r"(This README documents )v" + VERSION_PATTERN + r"\.",
        lambda m: m.group(1) + f"v{new_version}.",
        section,
        flags=re.IGNORECASE
    )

content = update_section(
    content,
    r"^##\s+FAQ\b",
    update_faq,
    required=False
)

# ---------------------------------------------------------------
# 15. UPDATE README REVISION HISTORY
# ---------------------------------------------------------------

def update_revision_history(section):
    row = (
        f"| {new_version} | {release_date} | "
        f"{release_summary} |"
    )

    if re.search(
        rf"^\|\s*{re.escape(new_version)}\s*\|",
        section,
        flags=re.MULTILINE
    ):
        section = re.sub(
            rf"^\|\s*{re.escape(new_version)}\s*\|.*$",
            row,
            section,
            count=1,
            flags=re.MULTILINE
        )
    else:
        rows = list(re.finditer(r"^\|.*\|.*\|.*\|$", section, re.MULTILINE))
        if rows:
            last = rows[-1]
            section = (
                section[:last.end()]
                + "\n"
                + row
                + section[last.end():]
            )
        else:
            section = section.rstrip() + "\n\n" + row + "\n"

    return section

content = update_section(
    content,
    r"^##\s+README Revision History",
    update_revision_history,
    required=False
)

# ---------------------------------------------------------------
# 16. UPDATE MAINTAINER SIGN-OFF TEMPLATE ONLY
# ---------------------------------------------------------------

def update_signoff(section):
    section = re.sub(
        r"(^\s*\|\s*Release\s*\|\s*)v?" + VERSION_PATTERN + r"(\s*\|)",
        lambda m: m.group(1) + "v" + new_version + m.group(2),
        section,
        flags=re.MULTILINE | re.IGNORECASE
    )

    section = re.sub(
        r"(^\s*\|\s*Date\s*\|\s*).*?(\s*\|)",
        lambda m: m.group(1) + release_date + m.group(2),
        section,
        flags=re.MULTILINE | re.IGNORECASE
    )

    section = re.sub(
        r"(^\s*\|\s*Maintainer\s*\|\s*).*?(\s*\|)",
        lambda m: m.group(1) + maintainer + m.group(2),
        section,
        flags=re.MULTILINE | re.IGNORECASE
    )

    section = re.sub(
        r"(Release:\s*)v?" + VERSION_PATTERN,
        lambda m: m.group(1) + "v" + new_version,
        section,
        flags=re.IGNORECASE
    )

    section = re.sub(
        r"(Date:\s*)\d{1,2}\s+[A-Za-z]+\s+\d{4}",
        lambda m: m.group(1) + release_date,
        section,
        flags=re.IGNORECASE
    )

    return section

content = update_section(
    content,
    r"^##\s+Maintainer Sign-off Template",
    update_signoff,
    required=False
)

# ---------------------------------------------------------------
# 17. SAFETY VALIDATION
# ---------------------------------------------------------------

if not re.search(
    rf"Release documented:\s*v{re.escape(new_version)}",
    content,
    flags=re.IGNORECASE
):
    raise RuntimeError("Header version validation failed.")

if not re.search(
    rf"Latest development release documented here:\s*\*\*v{re.escape(new_version)}\*\*",
    content,
    flags=re.IGNORECASE
):
    raise RuntimeError("Introduction version validation failed.")

if content == original:
    print("[INFO] No changes were necessary.")
    sys.exit(0)

# ---------------------------------------------------------------
# 18. BACKUP AND WRITE
# ---------------------------------------------------------------

timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
backup = readme.with_name(
    f"{readme.name}.backup_{timestamp}"
)

shutil.copy2(readme, backup)

temporary = readme.with_name(readme.name + ".tmp")
temporary.write_text(content, encoding="utf-8")
temporary.replace(readme)

print()
print("==============================================")
print("       NEXVION README UPDATE SUCCESSFUL")
print("==============================================")
print(f"Previous version : v{old_version}")
print(f"New version      : v{new_version}")
print(f"Release date     : {release_date}")
print(f"Architectures    : {', '.join(architectures)}")
print(f"Maintainer       : {maintainer}")
print(f"Backup           : {backup}")
print(f"Updated file     : {readme}")
print("==============================================")
print("[IMPORTANT] Review README before publishing.")
print("[IMPORTANT] This script does not verify builds or tests.")
PY

if [[ $? -ne 0 ]]; then
    echo "[ERROR] README update failed."
    exit 1
fi