#pragma once
// ---------------------------------------------------------------------------
// Icons - Font Awesome Free 6 (Solid) code points used by the GUI, as UTF-8
// string literals. The glyphs are merged into the text fonts (see Theme.cpp),
// so an icon can be written inline: ImGui::Button(ICON_PLUS " Add").
// ---------------------------------------------------------------------------

#define ICON_RANGE_MIN 0xe000
#define ICON_RANGE_MAX 0xf8ff

#define ICON_GAUGE_HIGH                   "\xef\x98\xa5" // U+F625
#define ICON_USERS                        "\xef\x83\x80" // U+F0C0
#define ICON_USER_GRADUATE                "\xef\x94\x81" // U+F501
#define ICON_BOOK                         "\xef\x80\xad" // U+F02D
#define ICON_BOOK_OPEN                    "\xef\x94\x98" // U+F518
#define ICON_CLIPBOARD_LIST               "\xef\x91\xad" // U+F46D
#define ICON_FILE_LINES                   "\xef\x85\x9c" // U+F15C
#define ICON_TRIANGLE_EXCLAMATION         "\xef\x81\xb1" // U+F071
#define ICON_CIRCLE_NODES                 "\xee\x93\xa2" // U+E4E2
#define ICON_CALENDAR_DAYS                "\xef\x81\xb3" // U+F073
#define ICON_CALENDAR_CHECK               "\xef\x89\xb4" // U+F274
#define ICON_PALETTE                      "\xef\x94\xbf" // U+F53F
#define ICON_USER_GROUP                   "\xef\x94\x80" // U+F500
#define ICON_DATABASE                     "\xef\x87\x80" // U+F1C0
#define ICON_FOLDER_OPEN                  "\xef\x81\xbc" // U+F07C
#define ICON_PLUS                         "\xef\x81\xa7" // U+F067
#define ICON_PEN                          "\xef\x8c\x84" // U+F304
#define ICON_TRASH_CAN                    "\xef\x8b\xad" // U+F2ED
#define ICON_MAGNIFYING_GLASS             "\xef\x80\x82" // U+F002
#define ICON_CHECK                        "\xef\x80\x8c" // U+F00C
#define ICON_XMARK                        "\xef\x80\x8d" // U+F00D
#define ICON_PLAY                         "\xef\x81\x8b" // U+F04B
#define ICON_PAUSE                        "\xef\x81\x8c" // U+F04C
#define ICON_FORWARD_STEP                 "\xef\x81\x91" // U+F051
#define ICON_BACKWARD_STEP                "\xef\x81\x88" // U+F048
#define ICON_ROTATE_LEFT                  "\xef\x8b\xaa" // U+F2EA
#define ICON_ARROWS_ROTATE                "\xef\x80\xa1" // U+F021
#define ICON_FLOPPY_DISK                  "\xef\x83\x87" // U+F0C7
#define ICON_FILE_EXPORT                  "\xef\x95\xae" // U+F56E
#define ICON_CIRCLE_CHECK                 "\xef\x81\x98" // U+F058
#define ICON_CIRCLE_EXCLAMATION           "\xef\x81\xaa" // U+F06A
#define ICON_CIRCLE_INFO                  "\xef\x81\x9a" // U+F05A
#define ICON_WAND_MAGIC_SPARKLES          "\xee\x8b\x8a" // U+E2CA
#define ICON_BOLT                         "\xef\x83\xa7" // U+F0E7
#define ICON_SHUFFLE                      "\xef\x81\xb4" // U+F074
#define ICON_CHART_COLUMN                 "\xee\x83\xa3" // U+E0E3
#define ICON_CLOCK                        "\xef\x80\x97" // U+F017
#define ICON_GEAR                         "\xef\x80\x93" // U+F013
#define ICON_SLIDERS                      "\xef\x87\x9e" // U+F1DE
#define ICON_EYE                          "\xef\x81\xae" // U+F06E
#define ICON_ARROW_RIGHT                  "\xef\x81\xa1" // U+F061
#define ICON_ARROW_LEFT                   "\xef\x81\xa0" // U+F060
#define ICON_CHEVRON_RIGHT                "\xef\x81\x94" // U+F054
#define ICON_CHEVRON_DOWN                 "\xef\x81\xb8" // U+F078
#define ICON_GRADUATION_CAP               "\xef\x86\x9d" // U+F19D
#define ICON_USER                         "\xef\x80\x87" // U+F007
#define ICON_USER_PLUS                    "\xef\x88\xb4" // U+F234
#define ICON_USER_MINUS                   "\xef\x94\x83" // U+F503
#define ICON_TABLE                        "\xef\x83\x8e" // U+F0CE
#define ICON_TABLE_CELLS                  "\xef\x80\x8a" // U+F00A
#define ICON_CIRCLE                       "\xef\x84\x91" // U+F111
#define ICON_COPY                         "\xef\x83\x85" // U+F0C5
#define ICON_CAMERA                       "\xef\x80\xb0" // U+F030
#define ICON_ARROW_UP_RIGHT_FROM_SQUARE   "\xef\x82\x8e" // U+F08E
#define ICON_CALENDAR_XMARK               "\xef\x89\xb3" // U+F273
#define ICON_CALENDAR_PLUS                "\xef\x89\xb1" // U+F271
#define ICON_FILTER                       "\xef\x82\xb0" // U+F0B0
#define ICON_SCALE_BALANCED               "\xef\x89\x8e" // U+F24E
#define ICON_DIAGRAM_PROJECT              "\xef\x95\x82" // U+F542
#define ICON_LIGHTBULB                    "\xef\x83\xab" // U+F0EB
#define ICON_FLAG_CHECKERED               "\xef\x84\x9e" // U+F11E
#define ICON_HOURGLASS_HALF               "\xef\x89\x92" // U+F252
#define ICON_TROPHY                       "\xef\x82\x91" // U+F091
#define ICON_CLOCK_ROTATE_LEFT            "\xef\x87\x9a" // U+F1DA
#define ICON_ARROW_ROTATE_LEFT            "\xef\x83\xa2" // U+F0E2
#define ICON_UP_DOWN_LEFT_RIGHT           "\xef\x82\xb2" // U+F0B2
#define ICON_RIGHT_LEFT                   "\xef\x8d\xa2" // U+F362
#define ICON_BAN                          "\xef\x81\x9e" // U+F05E
#define ICON_LOCK                         "\xef\x80\xa3" // U+F023
#define ICON_SHIELD_HALVED                "\xef\x8f\xad" // U+F3ED
#define ICON_BOOKMARK                     "\xef\x80\xae" // U+F02E
#define ICON_LIST_CHECK                   "\xef\x82\xae" // U+F0AE
#define ICON_LIST                         "\xef\x80\xba" // U+F03A
#define ICON_CODE_BRANCH                  "\xef\x84\xa6" // U+F126
#define ICON_CHART_AREA                   "\xef\x87\xbe" // U+F1FE
#define ICON_CHART_BAR                    "\xef\x82\x80" // U+F080
#define ICON_CHART_PIE                    "\xef\x88\x80" // U+F200
#define ICON_CHART_LINE                   "\xef\x88\x81" // U+F201
#define ICON_CHART_SIMPLE                 "\xee\x91\xb3" // U+E473
#define ICON_BARS                         "\xef\x83\x89" // U+F0C9
#define ICON_ELLIPSIS                     "\xef\x85\x81" // U+F141
#define ICON_WAND_MAGIC                   "\xef\x83\x90" // U+F0D0
#define ICON_ROCKET                       "\xef\x84\xb5" // U+F135
#define ICON_BULLHORN                     "\xef\x82\xa1" // U+F0A1
#define ICON_CUBE                         "\xef\x86\xb2" // U+F1B2
#define ICON_LAYER_GROUP                  "\xef\x97\xbd" // U+F5FD
#define ICON_CALCULATOR                   "\xef\x87\xac" // U+F1EC
#define ICON_PUZZLE_PIECE                 "\xef\x84\xae" // U+F12E
#define ICON_USER_CHECK                   "\xef\x93\xbc" // U+F4FC
#define ICON_USER_XMARK                   "\xef\x88\xb5" // U+F235
#define ICON_CIRCLE_USER                  "\xef\x8a\xbd" // U+F2BD
#define ICON_BUILDING                     "\xef\x86\xad" // U+F1AD
#define ICON_BUILDING_COLUMNS             "\xef\x86\x9c" // U+F19C
#define ICON_SCHOOL                       "\xef\x97\x9a" // U+F5DA
