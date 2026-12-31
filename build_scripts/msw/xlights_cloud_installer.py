"""Write xLights_Cloud_64bit.iss from the official xLights_4_64bit_VS.iss.

xLights Cloud installs next to the official xLights instead of over it:
its own Inno AppId, folder, Start menu group and desktop icon. It leaves the
.xsq/.xsqz file associations to the official xLights, and its uninstaller
keeps the xLights settings both apps share (HKCU\\Software\\Xlights).

Usage: python xlights_cloud_installer.py <version>     e.g. 2026.19

Each replacement must match exactly once, so a change in the official script
stops the build here instead of producing a wrong installer.
"""
import re
import sys

SRC = "xLights_4_64bit_VS.iss"
DST = "xLights_Cloud_64bit.iss"
NAME = "xLights Cloud"


def replace_once(text, pattern, repl, what):
    new, count = re.subn(pattern, lambda _: repl, text, flags=re.M)
    if count != 1:
        sys.exit(f"xlights_cloud_installer: expected one '{what}' in {SRC}, found {count}")
    return new


def main():
    if len(sys.argv) != 2 or not re.fullmatch(r"\d{4}\.\d+(\.\d+)?", sys.argv[1]):
        sys.exit("usage: xlights_cloud_installer.py <version, e.g. 2026.19>")
    version = sys.argv[1]

    with open(SRC, encoding="utf-8-sig") as f:
        text = f.read()

    text = replace_once(text, r"^AppName=.*$", f"AppId=xLightsCloud\nAppName={NAME}", "AppName")
    text = replace_once(text, r"^AppVersion=.*$", f"AppVersion={version}", "AppVersion")
    text = replace_once(text, r"^DefaultDirName=.*$", f"DefaultDirName={{commonpf64}}\\{NAME}", "DefaultDirName")
    text = replace_once(text, r"^DefaultGroupName=.*$", f"DefaultGroupName={NAME}", "DefaultGroupName")
    text = replace_once(text, r"^OutputBaseFilename=.*$", f"OutputBaseFilename=xLightsCloud64_{version}", "OutputBaseFilename")
    text = replace_once(text, r"^ChangesAssociations\s*=.*$", "ChangesAssociations=no", "ChangesAssociations")
    text = replace_once(text, r'^Name: "\{group\}\\xLights64";', f'Name: "{{group}}\\{NAME}";', "Start menu icon")
    text = replace_once(text, r'^Name: "\{commondesktop\}\\xLights64";', f'Name: "{{commondesktop}}\\{NAME}";', "desktop icon")

    # Drop the whole [Registry] section: file associations and the uninstall
    # flag that would delete the settings shared with the official xLights.
    text = replace_once(text, r"^\[Registry\]\n(?:(?!^\[).*\n?)*", "", "[Registry] section")

    # A release built again keeps its version number, and Setup skips a program
    # that has the same version as the installed one.
    program = r'^Source: "../../xlights/x64/Release/xLights\.exe"; DestDir: "\{app\}"$'
    text = replace_once(text, program,
                        'Source: "../../xlights/x64/Release/xLights.exe"; DestDir: "{app}"; Flags: ignoreversion', "program file")

    # English and French setup: Inno picks the Windows language and only asks
    # when it has no match. The three hard-coded English texts become messages.
    text = replace_once(text, r"^\[Setup\]$", "[Setup]\nShowLanguageDialog=auto", "[Setup] header")
    text = replace_once(text, r'GroupDescription: "Do you want to create desktop icon\?"',
                        'GroupDescription: "{cm:DesktopIconGroup}"', "desktop icon question")
    text = replace_once(text, r'StatusMsg: "Installing VC\+\+ Redistributables\.\.\."',
                        'StatusMsg: "{cm:InstallingVCRedist}"', "VC++ status message")
    text = replace_once(text, r'Description: "Launch application"',
                        f'Description: "{{cm:LaunchProgram,{NAME}}}"', "launch checkbox")
    text += (
        "\n[Languages]\n"
        'Name: "en"; MessagesFile: "compiler:Default.isl"\n'
        'Name: "fr"; MessagesFile: "compiler:Languages\\French.isl"\n'
        "\n[CustomMessages]\n"
        "en.DesktopIconGroup=Do you want to create a desktop icon?\n"
        "fr.DesktopIconGroup=Voulez-vous créer une icône sur le bureau ?\n"
        "en.InstallingVCRedist=Installing VC++ Redistributables...\n"
        "fr.InstallingVCRedist=Installation des composants Visual C++...\n"
    )

    # utf-8-sig: Inno Setup needs the BOM to read the accented French text.
    with open(DST, "w", encoding="utf-8-sig") as f:
        f.write(text)
    print(f"Wrote {DST} for {NAME} {version}")


if __name__ == "__main__":
    main()
