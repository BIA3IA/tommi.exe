#include <iterator>

#include "object_frames.h"

namespace game {

namespace {

// Lavagna con la lezione di ieri: legge di Ohm, una resistenza, un'onda. Il bordo è il gesso.
constexpr const char* kBoardRows[] = {
    "++++++++++++++++++++++++++++++++++++++++",
    "++++++++++++++++++++++++++++++++++++++++",
    "++....................................++",
    "++..#.#.....##..###...................++",
    "++..#.#.###.#.#..#......####..........++",
    "++..#.#.....##...#.....##..##.........++",
    "++..#.#.###.#.#..#....##....##........++",
    "++...#......#.#.###..##......##.......++",
    "++............................##....#.++",
    "++.............................##..##.++",
    "++.......#...#..................####..++",
    "++.#####.#.#.#.#.#####................++",
    "++......#...#...#.....................++",
    "++....................................++",
    "++++++++++++++++++++++++++++++++++++++++",
    "++++++++++++++++++++++++++++++++++++++++",
};
constexpr FrameStyle kBoard = {kBoardRows, 40, 16, 1, 0xDEFB, 0xA3A6, Border::Wavy, 2};
static_assert(engine::DialogBox::fits(kBoard));

// Il proiettore appeso al soffitto, col fascio che si apre verso il testo.
constexpr const char* kProjectorRows[] = {
    "..############..",
    ".##...#########.",
    ".#.++.#.#.#.#.#.",
    ".##...#########.",
    "..############..",
    "...+...+..+...+.",
    "..+...+...+....+",
    ".+...+....+.....",
};
constexpr FrameStyle kProjector = {kProjectorRows, 16, 8, 2, 0x9CF3, 0xFFB0, Border::Stepped, 3};
static_assert(engine::DialogBox::fits(kProjector));

// Sulla cattedra il pennarello è senza tappo, e ha già lasciato il segno.
constexpr const char* kLecternRows[] = {
    "....#############.",
    ".++##############.",
    "+++#+++++++++####.",
    ".++##############.",
    "....#############.",
    "..................",
    ".+++...+++...+++..",
    "...+++++.+++++.+++",
};
constexpr FrameStyle kLectern = {kLecternRows, 18, 8, 2, 0xDDF3, 0xD8E4, Border::Scroll, 2};
static_assert(engine::DialogBox::fits(kLectern));

// L'orario del cartello su una targhetta; i rivetti sono rossi come un divieto.
constexpr const char* kSignRows[] = {
    "+++++++++++++++++++",
    "+###.###...###.###+",
    "+..#.#.#.#.#.#.#.#+",
    "+###.#.#...#.#.#.#+",
    "+#...#.#.#.#.#.#.#+",
    "+###.###...###.###+",
    "+++++++++++++++++++",
};
constexpr FrameStyle kSign = {kSignRows, 19, 7, 2, 0xDDF3, 0xD8A3, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kSign));

// Gli otto PC del percorso condividono la cornice: un colore per banco sembrerebbe un indizio.
constexpr const char* kDeskRows[] = {
    "##############",
    "#++++++++++++#",
    "#+#####++++++#",
    "#++++++++++++#",
    "#+#########++#",
    "#++++++++++++#",
    "##############",
    ".....####.....",
};
constexpr FrameStyle kDesk = {kDeskRows, 14, 8, 2, 0xDDF3, 0x64F5, Border::Double, 2};
static_assert(engine::DialogBox::fits(kDesk));

// La spina fuori dalla presa: anche il bordo è un circuito interrotto.
constexpr const char* kUnpluggedRows[] = {
    "##..................",
    "##.........####.....",
    ".#..+++++.#####.....",
    "##........#######...",
    ".#..+++++.#####.##..",
    "##.........####...##",
    "##.................#",
};
constexpr FrameStyle kUnplugged = {kUnpluggedRows, 20, 7, 2, 0xB596, 0xFEA0, Border::Dashed, 2};
static_assert(engine::DialogBox::fits(kUnplugged));

// L'ESP32 di Bia: schermatura, antenna a serpentina e piedini saldati come il bordo.
constexpr const char* kEsp32Rows[] = {
    "#.#.#.#.#.#.#.#.#",
    ".................",
    ".++++++++++.###.#",
    ".++++++++++.#.#.#",
    ".++++++++++.#.#.#",
    ".++++++++++.#.###",
    ".................",
    "#.#.#.#.#.#.#.#.#",
};
constexpr FrameStyle kEsp32 = {kEsp32Rows, 17, 8, 2, 0xDDAE, 0xBDF7, Border::Jagged, 2};
static_assert(engine::DialogBox::fits(kEsp32));

}  // namespace

const ObjectFrame kAulaObjectFrames[] = {
    {"aula_board", &kBoard},
    {"aula_projector", &kProjector},
    {"aula_lectern", &kLectern},
    {"aula_sign", &kSign},
    {"aula_desk_*", &kDesk},
    {"aula_unplugged_pc", &kUnplugged},
    {"bia_esp32", &kEsp32},
};
const std::size_t kAulaObjectFrameCount = std::size(kAulaObjectFrames);

}  // namespace game
