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
        "rect": [
            100.0,
            92.0,
            950.0,
            780.0
        ],
        "boxes": [
            {
                "box": {
                    "id": "obj-title",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [
                        24.0,
                        8.0,
                        750.0,
                        24.0
                    ],
                    "text": "mx.markdown: highlighting and editing",
                    "fontface": 1,
                    "fontsize": 16.0
                }
            },
            {
                "box": {
                    "id": "obj-what",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [
                        24.0,
                        34.0,
                        900.0,
                        20.0
                    ],
                    "text": "1. Colors. Lock the patcher. Read down the source; each line says its color. Type ``` on an empty line: the lines below turn green. Then try each theme."
                }
            },
            {
                "box": {
                    "attr": "theme",
                    "id": "obj-theme",
                    "maxclass": "attrui",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [
                        ""
                    ],
                    "parameter_enable": 0,
                    "patching_rect": [
                        24.0,
                        60.0,
                        300.0,
                        22.0
                    ]
                }
            },
            {
                "box": {
                    "border": 1,
                    "file": "",
                    "fontface": 0,
                    "id": "obj-split",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "# Heading: purple, with `code` in green\n\nColor names are for the theme `onedark`. Each line says what its source must look like.\n\n## Emphasis\n\n**Strong is red.** *Emphasis is cyan.* _So is this._ ~~Struck is grey.~~\n\n*Cyan, **with red inside**, then cyan.*\n\nNo color: snake_case_name, 2 * 3 * 4, **not closed.\n\nGreen escapes, no emphasis: \\*plain\\*\n\n## Code\n\nGreen: `one *no emphasis*` and ``two ` ticks``\n\n```c\n/* Fence lines orange, this green. */\n# not a heading, **not strong**\n~~~\n```\n\nBack to plain text.\n\n> ```\n> Green, in a quote.\n\nPlain: the fence ended with the quote.\n\n## Links\n\n[Yellow text](https://cycling74.com) and an orange URL.\n\nOrange: https://cycling74.com and <https://cycling74.com>\n\n[Yellow][ref], orange label. A yellow note[^1].\n\n[ref]: https://cycling74.com\n[^1]: Yellow label, plain text.\n\n## Lists\n\nMarkers use `operatorcolor`: the text color in `onedark`, pink in `dracula`.\n\n- One\n  - Nested, **red**\n    1. Numbered\n- [x] Orange box\n- [ ] Orange box\n- ```\n  Green, in a list.\n  ```\n\n## Quotes and rules\n\n> Grey marker, plain text.\n> > Two grey markers.\n\n> [!NOTE]\n> The line above: orange after the marker.\n\nThe next line is a rule, all grey:\n\n***\n\n## Tables\n\nLines use `operatorcolor`, like list markers.\n\n| Left | Right |\n|:-----|------:|\n| **red** | `green` |\n| a \\| b | [yellow](https://cycling74.com) |\n\n## Known limits\n\nThe page is right; the source is not colored.\n\n*Emphasis over\ntwo lines*\n\nUnderlined heading\n==================\n\nA | B\n--|--\nno | color\n\n    Indented code, plain.\n\n# The end: purple\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [
                        ""
                    ],
                    "patching_rect": [
                        24.0,
                        90.0,
                        900.0,
                        480.0
                    ],
                    "view": "split"
                }
            },
            {
                "box": {
                    "id": "obj-edit",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [
                        24.0,
                        586.0,
                        900.0,
                        20.0
                    ],
                    "text": "2. Editing. Double-click each box, locked and unlocked, in patching and in presentation mode. Unlocked, Max's plain text field opens.",
                    "presentation": 1,
                    "presentation_rect": [
                        24.0,
                        24.0,
                        900.0,
                        20.0
                    ]
                }
            },
            {
                "box": {
                    "border": 1,
                    "file": "",
                    "fontface": 0,
                    "id": "obj-default",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "**Default**\n\nLocked: nothing opens. [This link](https://cycling74.com) does.\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [
                        ""
                    ],
                    "patching_rect": [
                        24.0,
                        614.0,
                        216.0,
                        110.0
                    ],
                    "presentation": 1,
                    "presentation_rect": [
                        24.0,
                        52.0,
                        216.0,
                        110.0
                    ]
                }
            },
            {
                "box": {
                    "border": 1,
                    "file": "",
                    "fontface": 0,
                    "id": "obj-editlocked",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "**`@editlocked 1`**\n\nLocked: the themed editor opens. Esc shows the page.\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [
                        ""
                    ],
                    "patching_rect": [
                        252.0,
                        614.0,
                        216.0,
                        110.0
                    ],
                    "editlocked": 1,
                    "presentation": 1,
                    "presentation_rect": [
                        252.0,
                        52.0,
                        216.0,
                        110.0
                    ]
                }
            },
            {
                "box": {
                    "border": 1,
                    "file": "",
                    "fontface": 0,
                    "id": "obj-readonly",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "**`@readonly 1`**, `@editlocked 1`\n\nNothing opens, locked or unlocked.\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [
                        ""
                    ],
                    "patching_rect": [
                        480.0,
                        614.0,
                        216.0,
                        110.0
                    ],
                    "editlocked": 1,
                    "readonly": 1,
                    "presentation": 1,
                    "presentation_rect": [
                        480.0,
                        52.0,
                        216.0,
                        110.0
                    ]
                }
            },
            {
                "box": {
                    "border": 1,
                    "file": "",
                    "fontface": 0,
                    "id": "obj-empty",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [
                        ""
                    ],
                    "patching_rect": [
                        708.0,
                        614.0,
                        216.0,
                        110.0
                    ],
                    "presentation": 1,
                    "presentation_rect": [
                        708.0,
                        52.0,
                        216.0,
                        110.0
                    ]
                }
            },
            {
                "box": {
                    "id": "obj-empty-what",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [
                        708.0,
                        728.0,
                        216.0,
                        34.0
                    ],
                    "text": "Empty: shows a hint when unlocked, nothing when locked.",
                    "linecount": 2,
                    "presentation": 1,
                    "presentation_rect": [
                        708.0,
                        166.0,
                        216.0,
                        34.0
                    ]
                }
            },
            {
                "box": {
                    "id": "obj-more",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [
                        24.0,
                        728.0,
                        672.0,
                        34.0
                    ],
                    "text": "3. Open the themed editor in the second box, then unlock: the page returns. 4. Save and reopen: the second box still opens when locked.",
                    "linecount": 2,
                    "presentation": 1,
                    "presentation_rect": [
                        24.0,
                        166.0,
                        672.0,
                        34.0
                    ]
                }
            }
        ],
        "lines": [
            {
                "patchline": {
                    "destination": [
                        "obj-split",
                        0
                    ],
                    "source": [
                        "obj-theme",
                        0
                    ]
                }
            }
        ],
        "autosave": 0
    }
}
