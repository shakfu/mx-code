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
                    "attr": "view",
                    "id": "obj-3",
                    "maxclass": "attrui",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "parameter_enable": 0,
                    "patching_rect": [ 24.0, 48.0, 380.0, 22.0 ]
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
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "Alice went down the rabbit hole out of **curiosity, rather than deliberate intention**.\n\nAt the beginning of *Alice’s Adventures in Wonderland*, Alice is bored sitting beside her sister. When she sees a White Rabbit take a watch out of its waistcoat pocket, she becomes fascinated by the impossibility of what she has witnessed:\n\n> Burning with curiosity, she ran across the field after it, and fortunately was just in time to see it pop down a large rabbit-hole under the hedge.\n\nThere is an important distinction between the two passages you quoted:\n\n- **Entering the rabbit hole was voluntary.** Alice chose to follow the Rabbit without considering the consequences.\n- **Falling down the well was involuntary.** Once the tunnel suddenly dipped, she had no opportunity to stop herself.\n\nOn a deeper literary level, the rabbit hole represents the transition from the familiar, rational world into the unknown. Alice's curiosity overrides her instinct for self-preservation, and what begins as an innocent investigation becomes an adventure beyond her control.\n",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 24.0, 82.0, 749.0, 393.0 ],
                    "view": "split"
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
                    "text": "mx.markdown: split view"
                }
            }
        ],
        "lines": [
            {
                "patchline": {
                    "destination": [ "obj-2", 0 ],
                    "source": [ "obj-3", 0 ]
                }
            }
        ],
        "autosave": 0
    }
}