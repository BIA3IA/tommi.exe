#include <iterator>

#include "object_frames.h"

namespace game {

namespace {

// I sedici tubi sono un enigma solo: stessa cornice per tutti, con il mana che scorre.
constexpr const char* kPipeRows[] = {
    "###....###", "#+#....#+#", "#+######+#", "#++++++++#",
    "#####+####", "....#+#...", "....#+#...", "....###...",
};
constexpr FrameStyle kPipe = {kPipeRows, 10, 8, 2, 0x8C71, 0xA29F, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kPipe));

// La pupilla è una fessura: resta nera, così si nota come quella del gatto.
constexpr const char* kEyeRows[] = {
    "....#####....", "..##++.++##..", ".#++++.++++#.", "#+++++.+++++#",
    ".#++++.++++#.", "..##++.++##..", "....#####....",
};
constexpr FrameStyle kEye = {kEyeRows, 13, 7, 2, 0xC4BF, 0x923C, Border::Scroll, 3};
static_assert(engine::DialogBox::fits(kEye));

// Tre monitor sulla scrivania, tre motivi; i quadratini sono i soggetti anneriti.
constexpr const char* kMonitorRows[] = {
    "#########", "#.......#", "#.++.++.#", "#.++.++.#", "#.......#", "#########", "...###...", "..#####..",
};
constexpr FrameStyle kMonitors = {kMonitorRows, 9, 8, 2, 0xB5B6, 0x6D76, Border::Stepped, 3};
static_assert(engine::DialogBox::fits(kMonitors));

constexpr const char* kStaticRows[] = {
    "..#....#..", "...#..#...", "##########", "#+.+..+..#",
    "#..+.+.+.#", "#.+..+..+#", "##########", ".#......#.",
};
constexpr FrameStyle kStatic = {kStaticRows, 10, 8, 2, 0x6D76, 0xFFFF, Border::Jagged, 2};
static_assert(engine::DialogBox::fits(kStatic));

// Tricorno e cappotto; la faccia c'è, ma senza lineamenti.
constexpr const char* kPirateRows[] = {
    "...######...", "#.########.#", "############", "....++++....",
    "...++++++...", "....++++....", "..########..", ".##########.",
};
constexpr FrameStyle kPirate = {kPirateRows, 12, 8, 2, 0x8C51, 0xD69A, Border::Wavy, 2};
static_assert(engine::DialogBox::fits(kPirate));

constexpr const char* kCableRows[] = {
    "..##....######+", ".#..#..#######.", "#....#.#+++###.",
    "#.....##+++###.", ".#.....#######+", "..##....######.",
};
constexpr FrameStyle kCables = {kCableRows, 15, 6, 2, 0x94B2, 0xFEA0, Border::Wavy, 2};
static_assert(engine::DialogBox::fits(kCables));

// Il prompt e il lucchetto del registro bloccato.
constexpr const char* kTerminalRows[] = {
    "........##..", "#......#..#.", ".#.....#..#.", "..#...######",
    ".#....##..##", "#.....###.##", "...+++######",
};
constexpr FrameStyle kTerminal = {kTerminalRows, 12, 7, 2, 0x3FE8, 0xFFFF, Border::Dashed, 2};
static_assert(engine::DialogBox::fits(kTerminal));

// Nessun morso: le mele sono sempre tutte lì.
constexpr const char* kAppleRows[] = {
    "....+++..", "....+....", ".###.###.", "#########",
    "#.#######", "#########", ".#######.", "..##.##..",
};
constexpr FrameStyle kApples = {kAppleRows, 9, 8, 2, 0xE8E4, 0x2E45, Border::Double, 3};
static_assert(engine::DialogBox::fits(kApples));

// Tre armadi, un disegno: solo NAYRU ha il led acceso, le altre due dee dormono.
constexpr const char* kRackRows[] = {
    "########", "#......#", "#.####+#", "#......#", "#.####.#", "#......#", "########", ".#....#.",
};
constexpr FrameStyle kNayru = {kRackRows, 8, 8, 2, 0x4E7F, 0xFFFC, Border::Riveted, 3};
constexpr FrameStyle kDin = {kRackRows, 8, 8, 2, 0xE124, 0, Border::Riveted, 2};
constexpr FrameStyle kFarore = {kRackRows, 8, 8, 2, 0x2E45, 0, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kNayru));
static_assert(engine::DialogBox::fits(kDin));
static_assert(engine::DialogBox::fits(kFarore));

// I trattini e gli archi ai lati: la sedia sta ancora girando.
constexpr const char* kChairRows[] = {
    "..######..", "+.######.+", "+.######.+", ".########.",
    "....##....", "....##....", "..######..", ".#..##..#.",
};
constexpr FrameStyle kChair = {kChairRows, 10, 8, 2, 0x9297, 0xD69F, Border::Dashed, 2};
static_assert(engine::DialogBox::fits(kChair));

constexpr const char* kSwitchRows[] = {
    "....+....", "..+++++..", "....+....", "#########", "#.......#", "#########", ".#######.", "..#...#..",
};
constexpr FrameStyle kSwitch = {kSwitchRows, 9, 8, 2, 0x7BCF, 0x4D1F, Border::Stepped, 2};
static_assert(engine::DialogBox::fits(kSwitch));

}  // namespace

const ObjectFrame kObserverObjectFrames[] = {
    {"observer_pipe_*", &kPipe},
    {"observer_eye", &kEye},
    {"observer_monitors", &kMonitors},
    {"observer_static", &kStatic},
    {"observer_pirate", &kPirate},
    {"observer_cables", &kCables},
    {"observer_log_terminal", &kTerminal},
    {"observer_apples", &kApples},
    {"observer_nayru", &kNayru},
    {"observer_din", &kDin},
    {"observer_farore", &kFarore},
    {"observer_chair", &kChair},
    {"bia_switch", &kSwitch},
};
const std::size_t kObserverObjectFrameCount = std::size(kObserverObjectFrames);

}  // namespace game
