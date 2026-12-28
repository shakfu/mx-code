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
        "rect": [ 100.0, 92.0, 806.0, 774.0 ],
        "boxes": [
            {
                "box": {
                    "fontface": 1,
                    "fontsize": 16.0,
                    "id": "obj-title",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 24.0, 8.0, 750.0, 24.0 ],
                    "text": "mx.markdown: images from disk"
                }
            },
            {
                "box": {
                    "id": "obj-what",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 24.0, 34.0, 750.0, 20.0 ],
                    "text": "Each line says what must be below it. Click the dot in the link column: the browser opens, and link prints."
                }
            },
            {
                "box": {
                    "border": 1,
                    "file": "",
                    "fontface": 0,
                    "id": "obj-search",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "## Max's search path\n\nA green PNG:\n\n![png](mxmd_png.png)\n\nAn orange JPEG:\n\n![jpeg](mxmd_jpeg.jpg)\n\nA space in the name, written `%20`:\n\n![space](mxmd%20space.png)\n\nA red dot ![dot](mxmd_dot.png) in a line, with clear corners.\n\n| In a table | In a link |\n|---|---|\n| ![dot](mxmd_dot.png) | [![dot](mxmd_dot.png)](https://cycling74.com) |\n\n## No image\n\nNothing between the brackets: a missing file, then a web address.\n\n- (![none](mxmd_missing.png))\n- (![web](https://cycling74.com/favicon.ico))\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 24.0, 64.0, 370.0, 540.0 ]
                }
            },
            {
                "box": {
                    "border": 1,
                    "file": "test_markdown_images.md",
                    "fontface": 0,
                    "id": "obj-file",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "## Relative to @file\n\nThis text is `test_markdown_images.md`. A blue box:\n\n![relative](test_markdown_images/relative.png)\n\nThe same, with `./` in the path:\n\n![relative](./test_markdown_images/relative.png)\n\nReference style:\n\n![relative][pic]\n\n[pic]: test_markdown_images/relative.png\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 410.0, 64.0, 370.0, 540.0 ]
                }
            },
            {
                "box": {
                    "border": 1,
                    "file": "",
                    "fontface": 0,
                    "id": "obj-cut",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "`@fitimages 0` (default): cut off at the right edge\n\n![wide](mxmd_wide.png)\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 24.0, 616.0, 370.0, 132.0 ]
                }
            },
            {
                "box": {
                    "border": 1,
                    "file": "",
                    "fitimages": 1,
                    "fontface": 0,
                    "id": "obj-fit",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 0,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "`@fitimages 1`: both edges visible\n\n![wide](mxmd_wide.png)\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 410.0, 616.0, 370.0, 132.0 ]
                }
            }
        ],
        "lines": [],
        "autosave": 0
    }
}