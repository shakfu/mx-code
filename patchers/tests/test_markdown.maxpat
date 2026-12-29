{
    "patcher": {
        "fileversion": 1,
        "appversion": {
            "major": 9,
            "minor": 2,
            "revision": 2,
            "architecture": "x64",
            "modernui": 1
        },
        "classnamespace": "box",
        "rect": [ 162.0, 293.0, 806.0, 498.0 ],
        "boxes": [
            {
                "box": {
                    "attr": "fontname",
                    "id": "obj-3",
                    "maxclass": "attrui",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "parameter_enable": 0,
                    "patching_rect": [ 410.0, 54.0, 380.0, 22.0 ]
                }
            },
            {
                "box": {
                    "file": "",
                    "fontface": 0,
                    "fontname": "American Typewriter",
                    "id": "obj-2",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 335,
                    "mx.markdown_scroll": 25.0,
                    "mx.markdown_text": "\n> In another moment down went Alice after it, never once considering how in the world she was to get out again.\n\n> The rabbit-hole went straight on like a tunnel for some way, and then dipped suddenly down, so suddenly that Alice had not a moment to think about stopping herself before she found herself falling down a very deep well.\n\nAlice went down the rabbit hole out of **curiosity, rather than deliberate intention**.\n\nAt the beginning of *Alice’s Adventures in Wonderland*, Alice is bored sitting beside her sister. When she sees a White Rabbit take a watch out of its waistcoat pocket, she becomes fascinated by the impossibility of what she has witnessed:\n\n> Burning with curiosity, she ran across the field after it, and fortunately was just in time to see it pop down a large rabbit-hole under the hedge.\n\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 410.0, 88.0, 372.0, 340.0 ]
                }
            },
            {
                "box": {
                    "attr": "border",
                    "id": "obj-1",
                    "maxclass": "attrui",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "parameter_enable": 0,
                    "patching_rect": [ 24.0, 54.0, 380.0, 22.0 ]
                }
            },
            {
                "box": {
                    "fontface": 1,
                    "fontsize": 16.0,
                    "id": "obj-title",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 24.0, 8.0, 520.0, 24.0 ],
                    "text": "mx.markdown: a Markdown comment, rendered as HTML"
                }
            },
            {
                "box": {
                    "border": 1,
                    "file": "",
                    "fontface": 0,
                    "id": "obj-md",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 610,
                    "mx.markdown_scroll": 25.0,
                    "mx.markdown_text": "# mx.markdown\n\nA comment with **bold**, *italic*, `code` and [links](https://docs.cycling74.com). Unlock the patcher and double-click to edit, Esc to finish.\n\n## Header 2\n\nLorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor incididunt ut labore et dolore magna aliqua. Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris nisi ut aliquip ex ea commodo consequat. \n\n### Header 3\n\nDuis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla pariatur. Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia deserunt mollit anim id est laborum.",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 24.0, 88.0, 380.0, 340.0 ]
                }
            },
            {
                "box": {
                    "id": "obj-print",
                    "maxclass": "newobj",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 24.0, 444.0, 110.0, 22.0 ],
                    "text": "print mx.markdown"
                }
            }
        ],
        "lines": [
            {
                "patchline": {
                    "destination": [ "obj-md", 0 ],
                    "source": [ "obj-1", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-2", 0 ],
                    "source": [ "obj-3", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-print", 0 ],
                    "source": [ "obj-md", 0 ]
                }
            }
        ],
        "autosave": 0
    }
}