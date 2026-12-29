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
        "rect": [ 313.0, 302.0, 815.0, 495.0 ],
        "boxes": [
            {
                "box": {
                    "attr": "direction",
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
                    "fontsize": 14.0,
                    "id": "obj-2",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 1203,
                    "mx.markdown_scroll": 0.0,
                    "mx.markdown_text": "هناك حقيقة مثبتة منذ زمن طويل وهي أن المحتوى المقروء لصفحة ما سيلهي القارئ عن التركيز على الشكل الخارجي للنص أو شكل توضع الفقرات في الصفحة التي يقرأها. ولذلك يتم استخدام طريقة لوريم إيبسوم لأنها تعطي توزيعاَ طبيعياَ -إلى حد ما- للأحرف عوضاً عن استخدام \"هنا يوجد محتوى نصي، هنا يوجد محتوى نصي\" فتجعلها تبدو (أي الأحرف) وكأنها نص مقروء. العديد من برامح النشر المكتبي وبرامح تحرير صفحات الويب تستخدم لوريم إيبسوم بشكل إفتراضي كنموذج عن النص، وإذا قمت بإدخال \"lorem ipsum\" في أي محرك بحث ستظهر العديد من المواقع الحديثة العهد في نتائج البحث. على مدى السنين ظهرت نسخ جديدة ومختلفة من نص لوريم إيبسوم، أحياناً عن طريق الصدفة، وأحياناً عن عمد كإدخال بعض العبارات الفكاهية إليها.",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 410.0, 89.0, 388.0, 221.0 ]
                }
            },
            {
                "box": {
                    "attr": "direction",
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
                    "patching_rect": [ 24.0, 8.0, 757.0, 24.0 ],
                    "text": "mx.markdown: right-to-left with table"
                }
            },
            {
                "box": {
                    "direction": "rtl",
                    "file": "",
                    "fontface": 0,
                    "id": "obj-md",
                    "maxclass": "mx.markdown",
                    "mx.markdown_caret": 610,
                    "mx.markdown_scroll": 25.0,
                    "mx.markdown_text": "# عنوان رئيسي\n## عنوان فرعي\n\nهذا نص عربي عادي مع **نص عريض** و*نص مائل* و`كود مضمن`.\n\n> اقتباس عربي يظهر من اليمين إلى اليسار.\n\n### قائمة غير مرتبة\n- العنصر الأول\n- العنصر الثاني\n  - عنصر فرعي\n\n### قائمة مرتبة\n1. الخطوة الأولى\n2. الخطوة الثانية\n\n### جدول\n\n| العمود الأول | العمود الثاني |\n| --- | --- |\n| قيمة ١ | قيمة ٢ |\n| `RTL` | `Markdown` |\n\n[رابط إلى دليل ماركداون](https://www.markdownguide.org/tools/dawin/)",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 24.0, 89.0, 363.5, 407.0 ]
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
            }
        ],
        "autosave": 0
    }
}