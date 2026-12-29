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
        "rect": [ 100.0, 100.0, 880.0, 498.0 ],
        "boxes": [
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
                    "id": "obj-md",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "# mx.markdown\n\nA comment with **bold**, *italic*, `code` and [links](https://docs.cycling74.com). Unlock the patcher and double-click to edit, Esc to finish.\n\n1. Numbered lists\n2. - [x] and tasks\n\n| Message | Effect |\n|---|---|\n| `html` | sends the page |\n| `fit` | box height follows the text |\n\n> [!TIP]\n> Links with other targets, such as [help](cycle~.maxhelp), go to the outlet.\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 24.0, 88.0, 380.0, 340.0 ]
                }
            },
            {
                "box": {
                    "id": "obj-live-c",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 424.0, 88.0, 300.0, 20.0 ],
                    "text": "@view split: the page follows each keystroke"
                }
            },
            {
                "box": {
                    "bgfill": 1,
                    "file": "",
                    "id": "obj-live",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "## Live\n\nType *here*; the page is on the right.\n\n- one\n- two\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 424.0, 112.0, 420.0, 170.0 ],
                    "view": "split"
                }
            },
            {
                "box": {
                    "id": "obj-html",
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 424.0, 300.0, 40.0, 22.0 ],
                    "text": "html"
                }
            },
            {
                "box": {
                    "id": "obj-fit",
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 472.0, 300.0, 30.0, 22.0 ],
                    "text": "fit"
                }
            },
            {
                "box": {
                    "id": "obj-set",
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 510.0, 300.0, 200.0, 22.0 ],
                    "text": "set # Set from a *message*"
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
            },
            {
                "box": {
                    "bgfill": 1,
                    "file": "",
                    "id": "obj-target",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "The messages above come here.",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 424.0, 340.0, 420.0, 88.0 ]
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
                    "destination": [ "obj-target", 0 ],
                    "source": [ "obj-fit", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-target", 0 ],
                    "source": [ "obj-html", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-print", 0 ],
                    "source": [ "obj-md", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-target", 0 ],
                    "source": [ "obj-set", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-print", 0 ],
                    "source": [ "obj-target", 0 ]
                }
            }
        ],
        "autosave": 0
    }
}