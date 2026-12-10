#!/usr/bin/env python3
"""Create the permanent release keystore ONCE and print the GitHub secrets for CI.

Android only installs an APK over an existing app if both are signed with the SAME key.
Keep nzportable-release.keystore and its password safe and NEVER commit them: if the key is
lost, every user has to uninstall the game (and lose its data) once more.
"""
import base64, getpass, os, pathlib, secrets, shutil, subprocess, sys

OUT = pathlib.Path("nzportable-release.keystore")
ALIAS = "nzportable"

def main():
    keytool = shutil.which("keytool") or (os.path.join(os.environ["JAVA_HOME"], "bin", "keytool") if os.environ.get("JAVA_HOME") else None)
    if not keytool:
        sys.exit("keytool not found: install a JDK or set JAVA_HOME")
    if OUT.exists():
        sys.exit(f"{OUT} already exists - refusing to overwrite the release key")
    password = secrets.token_urlsafe(24)
    subprocess.run([keytool, "-genkeypair", "-keystore", str(OUT), "-storetype", "PKCS12", "-storepass", password,
                    "-keypass", password, "-alias", ALIAS, "-keyalg", "RSA", "-keysize", "4096", "-validity", "36500",
                    "-dname", "CN=NZPortable Android,O=NZPortable,C=US"], check=True)
    b64 = base64.b64encode(OUT.read_bytes()).decode()
    print(f"\nKeystore written to {OUT.resolve()}  (BACK IT UP, do not commit it)\n")
    print("Add these in GitHub: Settings -> Secrets and variables -> Actions -> New repository secret\n")
    print(f"  NZP_KEYSTORE_PASSWORD = {password}")
    print(f"  NZP_KEY_ALIAS         = {ALIAS}")
    print("  NZP_KEYSTORE_B64      = (the single line below)\n")
    print(b64)

if __name__ == "__main__":
    main()
