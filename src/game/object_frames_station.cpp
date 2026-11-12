#include <iterator>

#include "object_frames.h"

namespace game {

namespace {

// Lo snack misterioso: una goccia di pioggia incartata da regalo.
constexpr const char* kVendingRows[] = {
    "#.........#", "##..###..##", "###+++++###", "##+++++++##", "###+++++###", "##..###..##", "#.........#",
};
constexpr FrameStyle kVending = {kVendingRows, 11, 7, 2, 0xE8E4, 0x5D9F, Border::Dashed, 2};
static_assert(engine::DialogBox::fits(kVending));

// I tre orologi sono parenti: stessa cassa a rivetti, ognuno con il suo modo di sbagliare.
// Quello indietro si porta dietro le frecce del riavvolgimento.
constexpr const char* kClockLeftRows[] = {
    "...........#####.....",
    ".........##.....##...",
    "........#....#....#..",
    "..+..+.#...........#.",
    ".++.++.#.....+.....#.",
    "++.++.#......+......#",
    ".++.++#......+......#",
    "..+..+#.#....+....#.#",
    "......#.....+.......#",
    "......#....+........#",
    ".......#..+........#.",
    ".......#...........#.",
    "........#....#....#..",
    ".........##.....##...",
    "...........#####.....",
};
constexpr FrameStyle kClockLeft = {kClockLeftRows, 21, 15, 1, 0xED67, 0xCE57, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kClockLeft));

// Fermo alle cinque e qualcosa, con il diamante blu sotto le lancette.
constexpr const char* kClockMiddleRows[] = {
    ".....#####.....",
    "...##.....##...",
    "..#....#....#..",
    ".#...........#.",
    ".#...........#.",
    "#.........##..#",
    "#.......###...#",
    "#.#....##...#.#",
    "#......##.....#",
    "#...+...#.....#",
    ".#.+++..#....#.",
    ".#..+........#.",
    "..#....#....#..",
    "...##.....##...",
    ".....#####.....",
};
constexpr FrameStyle kClockMiddle = {kClockMiddleRows, 15, 15, 1, 0xCE57, 0x2B7F, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kClockMiddle));

// Al posto delle lancette un punto di domanda: dice PRESTO, poi QUASI.
constexpr const char* kClockRightRows[] = {
    ".....#####.....",
    "...##.....##...",
    "..#....#....#..",
    ".#....+++....#.",
    ".#...++.++...#.",
    "#.........++..#",
    "#........++...#",
    "##......++...##",
    "#.......+.....#",
    "#.............#",
    ".#......+....#.",
    ".#...........#.",
    "..#....#....#..",
    "...##.....##...",
    ".....#####.....",
};
constexpr FrameStyle kClockRight = {kClockRightRows, 15, 15, 1, 0xB28A, 0xFEA0, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kClockRight));

// Gli arrivi di ieri: quattro righe sbavate, e a matita sole, pioggia, pioggia, sole.
constexpr const char* kTimetableRows[] = {
    "##########################",
    "#........................#",
    "#.+.+..###.##.#####.###..#",
    "#..+.....................#",
    "#.+.+..##.###.####.####..#",
    "#........................#",
    "#..#...####.#.###.###....#",
    "#.###....................#",
    "#..#...###.####.##.####..#",
    "#........................#",
    "#..#...##.###.####.##....#",
    "#.###....................#",
    "#..#...###.##.###.#####..#",
    "#........................#",
    "#.+.+..###.###.##.###....#",
    "##########################",
};
constexpr FrameStyle kTimetable = {kTimetableRows, 26, 16, 1, 0xCE57, 0xED67, Border::Dashed, 2};
static_assert(engine::DialogBox::fits(kTimetable));

// MILANO o ZÜRICH: la freccia punta da tutte e due le parti, i cartelli sono discreti.
constexpr const char* kSignsRows[] = {
    ".+++++++++++++++++++++++.",
    "+++++++++++++++++++++++++",
    "+++++#+++++++++++++#+++++",
    "++++##+++++++++++++##++++",
    "+++###############+###+++",
    "++####################+++",
    "+++###############+###+++",
    "++++##+++++++++++++##++++",
    "+++++#+++++++++++++#+++++",
    "+++++++++++++++++++++++++",
    ".+++++++++++++++++++++++.",
    "....#..............#.....",
    "....#..............#.....",
};
constexpr FrameStyle kSigns = {kSignsRows, 25, 13, 1, 0xEF7D, 0x34B7, Border::Stepped, 3};
static_assert(engine::DialogBox::fits(kSigns));

// La panchina bagnata, con la pioggia che ci cade sopra; il gatto non si siede.
constexpr const char* kBenchRows[] = {
    "..+......+......+......+..",
    "..+......+......+......+..",
    "......+......+......+.....",
    "......+......+......+.....",
    "..........................",
    "##########################",
    "##########################",
    "..........................",
    "##########################",
    "##########################",
    "..##..................##..",
    "..##..................##..",
    "..##..................##..",
    "..##..................##..",
};
constexpr FrameStyle kBench = {kBenchRows, 26, 14, 1, 0x9BD1, 0x6BD4, Border::Double, 2};
static_assert(engine::DialogBox::fits(kBench));

// Oggetti smarriti: l'ombrello e la medaglietta senza nome del collare.
constexpr const char* kLostRows[] = {
    "........#####...........",
    ".....###########........",
    "...###############......",
    "..#################.....",
    ".###################....",
    "#####################...",
    "#.###.###.#.###.###.#...",
    "..........#.............",
    "..........#.........+++.",
    "..........#........+...+",
    "..........#........+...+",
    "..........#..#......+++.",
    "...........##........+..",
    ".....................+..",
    "....................+++.",
    "...................+++++",
};
constexpr FrameStyle kLost = {kLostRows, 24, 16, 1, 0xC987, 0xDDAE, Border::Scroll, 2};
static_assert(engine::DialogBox::fits(kLost));

// Il foglio piegato sul tavolino, incollato dalle gocce.
constexpr const char* kTableRows[] = {
    "###############.....",
    "#.......#.....##....",
    "#..+....#.....#.#...",
    "#.......#..+..####..",
    "#.###...#........#..",
    "#.......#.####...#..",
    "#.####..#........#..",
    "#.......#.###....#..",
    "#..###..#......+.#..",
    "#.......#........#..",
    "#....+..#.####...#..",
    "#.......#........#..",
    "##################..",
};
constexpr FrameStyle kTable = {kTableRows, 20, 13, 1, 0xEF5B, 0x5D9F, Border::Scroll, 2};
static_assert(engine::DialogBox::fits(kTable));

// La pozzanghera dove manca il gatto: cerchi d'acqua e una goccia che arriva.
constexpr const char* kPuddleRows[] = {
    ".........+.........",
    ".........+.........",
    "........+++........",
    "...................",
    "......#######......",
    "...###.......###...",
    ".##....+++++....##.",
    "#....++.....++....#",
    ".##....+++++....##.",
    "...###.......###...",
    "......#######......",
};
constexpr FrameStyle kPuddle = {kPuddleRows, 19, 11, 1, 0x6BD4, 0x7DFF, Border::Wavy, 3};
static_assert(engine::DialogBox::fits(kPuddle));

// Quella larga sotto i distributori: dentro, capovolto, il rosso della macchinetta.
constexpr const char* kBigPuddleRows[] = {
    "........######################........",
    "....####......................####....",
    "..##.....++++++++++.................##",
    "##.......+..+..+..+...######.......###",
    "..##.....++++++++++................##.",
    "....####........................####..",
    "........########################......",
};
constexpr FrameStyle kBigPuddle = {kBigPuddleRows, 38, 7, 1, 0x2B7F, 0xE8E4, Border::Wavy, 2};
static_assert(engine::DialogBox::fits(kBigPuddle));

// Il terminale meteo in pieno protocollo pioggia: nuvola e fulmine sullo schermo.
constexpr const char* kWeatherRows[] = {
    "######################",
    "#....................#",
    "#.......####.........#",
    "#.....########.......#",
    "#...############.....#",
    "#..##############....#",
    "#.......++...........#",
    "#......++............#",
    "#.....+++++..........#",
    "#.......++...........#",
    "#......++............#",
    "#......+.............#",
    "######################",
    "........######........",
    "......##########......",
};
constexpr FrameStyle kWeather = {kWeatherRows, 22, 15, 1, 0xAD56, 0xFFE0, Border::Jagged, 2};
static_assert(engine::DialogBox::fits(kWeather));

// Il biglietto per CASA, perforato come il bordo.
constexpr const char* kTicketRows[] = {
    "############################",
    "#.......#..................#",
    "#.......#.......+..........#",
    "#.......#......+++.........#",
    ".#......#.....+++++.......#.",
    "..#.....#....+++++++.....#..",
    "..#.....#.....+...+......#..",
    ".#......#.....+.+++.......#.",
    "#.......#.....+.+++........#",
    "#.......#..................#",
    "#.......#..................#",
    "############################",
};
constexpr FrameStyle kTicket = {kTicketRows, 28, 12, 1, 0xDDAE, 0xE8E4, Border::Dashed, 3};
static_assert(engine::DialogBox::fits(kTicket));

// Vecchia RAM dal banco del mercatino: chip neri sulla scheda verde, contatti d'oro.
constexpr const char* kRamRows[] = {
    "##################################",
    "##.....##.....##.....##.....######",
    "##.....##.....##.....##.....###.##",
    "##.....##.....##.....##.....######",
    "##################################",
    "##################.###############",
    "+.+.+.+.+.+.+.+.+...+.+.+.+.+.+.+.",
    "+.+.+.+.+.+.+.+.+...+.+.+.+.+.+.+.",
};
constexpr FrameStyle kRam = {kRamRows, 34, 8, 1, 0x1B67, 0xDDAE, Border::Stepped, 2};
static_assert(engine::DialogBox::fits(kRam));

// Le chiavi di Nyx: anello, portachiavi viola, e i denti della chiave.
constexpr const char* kKeysRows[] = {
    "...+++............................",
    "..+...+...........................",
    "..+...+...######..................",
    "...+++...#......#.................",
    "....+...#........#................",
    "...+++..#...##...#################",
    "..+++++.#...##...#################",
    "..+++++.#........#......##.##.##..",
    "..+...+..#......#.......##.##.##..",
    "..+++++...######.........#..#..#..",
    "..+++++...........................",
    "...+++............................",
};
constexpr FrameStyle kKeys = {kKeysRows, 34, 12, 1, 0xBDF7, 0xB31C, Border::Stepped, 2};
static_assert(engine::DialogBox::fits(kKeys));

// Il quadro di Morbegno: montagne, il lago avvicinato apposta e il tramonto.
constexpr const char* kPosterRows[] = {
    "........................+++...",
    "......#................+++++..",
    ".....###.......#.......+++++..",
    "....#####.....###.......+++...",
    "...#######...#####............",
    "..#########.#######...#.......",
    ".#####################.##.....",
    "##############################",
    "..............................",
    ".##.###....+++++.....###.##...",
    "....##.##...+++....##.###.....",
    "..............................",
};
constexpr FrameStyle kPoster = {kPosterRows, 30, 12, 1, 0x7B34, 0xFC66, Border::Double, 2};
static_assert(engine::DialogBox::fits(kPoster));

}  // namespace

const ObjectFrame kStationObjectFrames[] = {
    {"station_vending", &kVending},
    {"station_clock_left", &kClockLeft},
    {"station_clock_middle", &kClockMiddle},
    {"station_clock_right", &kClockRight},
    {"station_timetable", &kTimetable},
    {"station_signs", &kSigns},
    {"station_bench", &kBench},
    {"station_lost_property", &kLost},
    {"station_table", &kTable},
    {"station_puddle", &kPuddle},
    {"station_big_puddle", &kBigPuddle},
    {"station_weather_terminal", &kWeather},
    {"station_ticket_machine", &kTicket},
    {"station_shop_window", &kRam},
    {"bia_keys", &kKeys},
    {"station_poster", &kPoster},
};
const std::size_t kStationObjectFrameCount = std::size(kStationObjectFrames);

}  // namespace game
