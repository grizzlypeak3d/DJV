# SPDX-License-Identifier: BSD-3-Clause
# Copyright Contributors to the DJV project.

"""Write the actions reference page from the application's own list.

"djv -actionsJSON" prints the menus, every action with its keys and
description, and every command; this writes them as the reference page, in
Markdown, for md2html.py. Made from the application rather than by hand, so
it cannot drift from it: the check below is what continuous integration runs.

    python3 actions2md.py DJV TMP actions.md
    python3 actions2md.py --check DJV TMP actions.md

DJV is the application, run with its settings and log in TMP so that it
neither reads nor writes the user's.
"""

import difflib
import json
import os
import re
import subprocess
import sys

INTRO = """# Actions reference

This reference contains all of the menu items in the application, with their
default keyboard shortcuts, command names, and descriptions.

For some keyboard shortcuts **Cmd** is used on macOS in place of **Ctrl**. The
keyboard shortcuts can be changed in the **Shortcuts** section of the
**Settings** tool.

Commands are how menu items can be activated from either the
[command line](command-line.html) or from [Python](python.html). The
arguments a command takes follow its description.
"""


def cell(text):
    """Text for a table cell: one line, with no column breaks in it."""
    return " ".join(text.split()).replace("|", "\\|")


def key(label):
    """A key as the page shows it, with a note such as "(not macOS)" after
    it rather than on the key."""
    m = re.match(r"(.*?) (\(.*\))$", label)
    return "<kbd>%s</kbd> %s" % m.groups() if m else "<kbd>%s</kbd>" % label


# The sub menus the application fills in itself, which have no actions to
# describe them, by their place in the menus. One missing here gets a
# general description.
LISTS = {
    "File > Recent >": "The list of recently opened files.",
    "File > Recent Playlists >": "The list of recent playlists.",
    "File > Current >": "The list of files currently open.",
    "File > Layers >": "The list of layers for the current file.",
    "File > Media References >": "The list of the current timeline's media references, such as proxies.",
    "Review > Recent >": "The list of recent reviews.",
    "Compare > B >": "The list of open files; check the ones to compare with the current file.",
    "Window > Resize >": "Resize the window to 1280x960, 1920x1080, or 3840x2160.",
}


def rows(items, actions, prefix="", menu=""):
    """The table rows of a menu's items, with sub menus' items under their
    titles."""
    out = []
    for item in items:
        if "action" in item:
            action = actions[item["action"]]
            keys = ", ".join(key(k) for k in action["shortcuts"])
            out.append("| %s | %s | `%s` | %s |" % (
                cell(prefix + action["text"]),
                keys,
                action["name"],
                cell(" ".join(filter(None, [
                    action["tooltip"],
                    action.get("arguments")])))))
        else:
            title = item["menu"]
            if item["items"]:
                out.extend(rows(item["items"], actions, prefix + title + " > ", menu))
            else:
                # Items the application makes rather than commands: the
                # recent files, the files to compare, the window sizes.
                path = prefix + title + " >"
                out.append("| %s | | | %s |" % (
                    cell(path),
                    LISTS.get(menu + " > " + path, "A list the application fills in.")))
    return out


def convert(data):
    actions = {a["name"]: a for a in data["actions"]}
    lines = [INTRO]
    for menu in data["menus"]:
        lines.append("## %s" % menu["menu"])
        lines.append("")
        lines.append("| Menu item | Keys | Command | Description |")
        lines.append("|---|---|---|---|")
        lines.extend(rows(menu["items"], actions, menu=menu["menu"]))
        lines.append("")
    commands = [c for c in data["commands"] if c["name"] not in actions]
    if commands:
        lines.append("## Commands without a menu item")
        lines.append("")
        lines.append("For scripts and the command line.")
        lines.append("")
        lines.append("| Command | Description |")
        lines.append("|---|---|")
        for command in commands:
            lines.append("| `%s` | %s |" % (command["name"], cell(command["doc"])))
        lines.append("")
    return "\n".join(lines)


def main(argv):
    check = "--check" in argv
    args = [a for a in argv if a != "--check"]
    if len(args) != 3:
        sys.exit(__doc__)
    exe, tmp, out = args
    result = subprocess.run(
        [
            exe, "-actionsJSON", "-resetSettings",
            "-settingsFile", os.path.join(tmp, "actions-settings.json"),
            "-logFile", os.path.join(tmp, "actions.log")
        ],
        capture_output=True,
        text=True,
        check=True)
    page = convert(json.loads(result.stdout))
    if check:
        with open(out, encoding="utf-8") as f:
            old = f.read()
        if old != page:
            # What differs, so a failure on a platform no one here builds
            # on says what it is.
            diff = difflib.unified_diff(
                old.splitlines(), page.splitlines(),
                "actions.md", "application", lineterm="")
            sys.exit("\n".join(list(diff)[:60]) + "\n\n%s is out of date with "
                     "the application; build the djvDocsActions target" % out)
        return
    with open(out, "w", encoding="utf-8") as f:
        f.write(page)


if __name__ == "__main__":
    main(sys.argv[1:])
