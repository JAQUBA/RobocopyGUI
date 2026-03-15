import re, os
Import("env")
rc = os.path.join(env.subst("$PROJECT_DIR"), "resources.rc")
if os.path.exists(rc):
    m = re.search(r'VALUE\s+"InternalName"\s*,\s*"([^"]+)"', open(rc, encoding="utf-8").read())
    if m:
        env.Replace(PROGNAME=m.group(1))
