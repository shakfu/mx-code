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
            100.0,
            806.0,
            800.0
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
                        20.0
                    ],
                    "text": "mx.markdown: images from disk",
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
                        750.0,
                        20.0
                    ],
                    "text": "Each line says what must be below it. Click the dot in the link column: the browser opens, and link prints."
                }
            },
            {
                "box": {
                    "id": "obj-search",
                    "maxclass": "mx.markdown",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [
                        ""
                    ],
                    "file": "",
                    "border": 1,
                    "patching_rect": [
                        24.0,
                        64.0,
                        370.0,
                        540.0
                    ],
                    "mx.markdown_text": "## Max's search path\n\nA green PNG:\n\n![png](mxmd_png.png)\n\nAn orange JPEG:\n\n![jpeg](mxmd_jpeg.jpg)\n\nA space in the name, written `%20`:\n\n![space](mxmd%20space.png)\n\nA red dot ![dot](mxmd_dot.png) in a line, with clear corners.\n\n| In a table | In a link |\n|---|---|\n| ![dot](mxmd_dot.png) | [![dot](mxmd_dot.png)](https://cycling74.com) |\n\n## No image\n\nNothing between the brackets: a missing file, then a web address.\n\n- (![none](mxmd_missing.png))\n- (![web](https://cycling74.com/favicon.ico))\n",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0
                }
            },
            {
                "box": {
                    "id": "obj-file",
                    "maxclass": "mx.markdown",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [
                        ""
                    ],
                    "file": "test_markdown_images.md",
                    "border": 1,
                    "patching_rect": [
                        410.0,
                        64.0,
                        370.0,
                        540.0
                    ],
                    "mx.markdown_text": "",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0
                }
            },
            {
                "box": {
                    "id": "obj-print",
                    "maxclass": "newobj",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [
                        24.0,
                        760.0,
                        110.0,
                        22.0
                    ],
                    "text": "print mx.markdown"
                }
            },
            {
                "box": {
                    "id": "obj-cut",
                    "maxclass": "mx.markdown",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [
                        ""
                    ],
                    "file": "",
                    "border": 1,
                    "patching_rect": [
                        24.0,
                        616.0,
                        370.0,
                        132.0
                    ],
                    "mx.markdown_text": "`@fitimages 0` (default): cut off at the right edge\n\n![wide](mxmd_wide.png)\n",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "fitimages": 0
                }
            },
            {
                "box": {
                    "id": "obj-fit",
                    "maxclass": "mx.markdown",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [
                        ""
                    ],
                    "file": "",
                    "border": 1,
                    "patching_rect": [
                        410.0,
                        616.0,
                        370.0,
                        132.0
                    ],
                    "mx.markdown_text": "`@fitimages 1`: both edges visible\n\n![wide](mxmd_wide.png)\n",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "fitimages": 1
                }
            }
        ],
        "lines": [
            {
                "patchline": {
                    "source": [
                        "obj-search",
                        0
                    ],
                    "destination": [
                        "obj-print",
                        0
                    ]
                }
            }
        ],
        "autosave": 0
    }
}