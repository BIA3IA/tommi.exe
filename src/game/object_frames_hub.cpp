#include <iterator>

#include "object_frames.h"

namespace game {

namespace {

// Le lucine saldate a mano: i rivetti del bordo e i '+' sono le stesse lampadine.
constexpr const char* kTreeRows[] = {
    "....+....", "...###...", "..#+###..", ".#####+#.", "..##+##..", ".#+#####.", "####+####", "....#....",
};
constexpr FrameStyle kTree = {kTreeRows, 9, 8, 2, 0x2D07, 0xFEA0, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kTree));

// Una porta che non si apre: il doppio bordo è lo stipite, la toppa ha le viti d'ottone.
constexpr const char* kDoorRows[] = {
    "+#####+", "##...##", "##...##", "###.###", "##...##", "#.....#", "#######",
};
constexpr FrameStyle kDoor = {kDoorRows, 7, 7, 2, 0xB2E5, 0xC44D, Border::Double, 2};
static_assert(engine::DialogBox::fits(kDoor));

constexpr const char* kMirrorRows[] = {
    "..####..", ".#..++#.", "#..++..#", "#.++...#", "#++...+#", ".#...+#.", "..####..", "...##...",
};
constexpr FrameStyle kMirror = {kMirrorRows, 8, 8, 2, 0xBB45, 0x8C79, Border::Scroll, 2};
static_assert(engine::DialogBox::fits(kMirror));

constexpr const char* kTerminalRows[] = {
    "#########", "#.......#", "#.+++++.#", "#.+++...#", "#.++..+.#", "#########", "...###...", "#########",
};
constexpr FrameStyle kTerminal = {kTerminalRows, 9, 8, 2, 0xFF16, 0x4E8A, Border::Stepped, 2};
static_assert(engine::DialogBox::fits(kTerminal));

// L'etichetta del nome resta vuota anche qui.
constexpr const char* kBowlRows[] = {
    "############", ".##########.", ".###++++###.", ".###+..+###.", ".###++++###.", "..########..", "...######...",
};
constexpr FrameStyle kBowl = {kBowlRows, 12, 7, 2, 0x6D14, 0xFF38, Border::Wavy, 2};
static_assert(engine::DialogBox::fits(kBowl));

constexpr const char* kCushionRows[] = {
    "...#####...", ".#########.", "###+#+#+###", "###########",
    "####+++####", "####+++####", ".#########.", "...#####...",
};
constexpr FrameStyle kCushion = {kCushionRows, 11, 8, 2, 0xB3F4, 0xE5D7, Border::Scroll, 2};
static_assert(engine::DialogBox::fits(kCushion));

// Due gruppi vecchi e una tacca sola, più chiara: quella recente.
constexpr const char* kTallyRows[] = {
    "#.#.#.#..#.#.#.#...", "#.#.#.##.#.#.#.##.+", "#.#.###..#.#.###..+", "#.###.#..#.###.#..+",
    "###.#.#..###.#.#..+", "###.#.#..###.#.#..+", "#.#.#.#..#.#.#.#..+",
};
constexpr FrameStyle kTally = {kTallyRows, 19, 7, 2, 0xBD35, 0xFFFF, Border::Dashed, 3};
static_assert(engine::DialogBox::fits(kTally));

constexpr const char* kPlantRows[] = {
    "...###...", ".#.###.#.", "###.#.###", ".##.#.##.", "....#....", ".+++++++.", "..+++++..", "..+++++..",
};
constexpr FrameStyle kPlant = {kPlantRows, 9, 8, 2, 0x9D48, 0xBB45, Border::Jagged, 2};
static_assert(engine::DialogBox::fits(kPlant));

constexpr const char* kStationRows[] = {
    ".########.", "#........#", "#........#", "##########", "#+######+#", "##########", ".#......#.", "#........#",
};
constexpr FrameStyle kStation = {kStationRows, 10, 8, 2, 0x6C9F, 0xFE60, Border::Dashed, 2};
static_assert(engine::DialogBox::fits(kStation));

constexpr const char* kObserverRows[] = {
    "+.........#.", ".........###", "....+..####.", ".....####...",
    "...####.....", ".....#......", "....#.#.....", "...#...#....",
};
constexpr FrameStyle kObserver = {kObserverRows, 12, 8, 2, 0xB39F, 0xFF96, Border::Double, 2};
static_assert(engine::DialogBox::fits(kObserver));

// Il foglio sulla porta: ELECTRIC SYSTEMS FOR TRANSPORTATION.
constexpr const char* kAulaRows[] = {
    "############", "#......+++.#", "#.....+++..#", "#....+++++.#",
    "#......++..#", "#.....++...#", "#....+.....#", "############",
};
constexpr FrameStyle kAula = {kAulaRows, 12, 8, 2, 0xD6B9, 0xFE60, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kAula));

constexpr const char* kCompressorRows[] = {
    "..##........", ".#..#.......", "..##...+++..", ".####.+...+.",
    "######+.+.+.", "######+...+.", "######.+++..", ".#..#.......",
};
constexpr FrameStyle kCompressor = {kCompressorRows, 12, 8, 2, 0xC985, 0xF604, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kCompressor));

// La lampada sopra la panca, quella che non si spegne mai.
constexpr const char* kBenchRows[] = {
    "..#####..", ".#######.", "#########", "..+.+.+..", "....#....", "..+.#.+..", "....#....", "..#####..",
};
constexpr FrameStyle kBench = {kBenchRows, 9, 8, 2, 0xC2C3, 0xF5CA, Border::Stepped, 2};
static_assert(engine::DialogBox::fits(kBench));

constexpr const char* kG5Rows[] = {
    ".##...##.", "#########", "#+++++.##", "#.#.#.#.#", "##.#.#.##", "#.#.#.#.#", "#########", ".##...##.",
};
constexpr FrameStyle kG5 = {kG5Rows, 9, 8, 2, 0xBDF7, 0x8C51, Border::Double, 2};
static_assert(engine::DialogBox::fits(kG5));

constexpr const char* kGpusRows[] = {
    "##############", "#..++....++..#", "#.+..+..+..+.#", "#.+..+..+..+.#",
    "#..++....++..#", "##############", ".#.#.#.#.#....",
};
constexpr FrameStyle kGpus = {kGpusRows, 14, 7, 2, 0xC145, 0x8C72, Border::Dashed, 3};
static_assert(engine::DialogBox::fits(kGpus));

// Libro, orologio, cuore, occhio, nello stesso ordine della porta.
constexpr const char* kSealsRows[] = {
    "###..##..##.##......",
    "#+#.#+.#.#####..###.",
    "#+#.#.+#..###..#.+.#",
    "###..##....#....###.",
};
constexpr FrameStyle kSeals = {kSealsRows, 20, 4, 2, 0xC44D, 0xEC94, Border::Wavy, 2};
static_assert(engine::DialogBox::fits(kSeals));

}  // namespace

const ObjectFrame kHubObjectFrames[] = {
    {"hub_tree", &kTree},
    {"hub_door", &kDoor},
    {"hub_mirror", &kMirror},
    {"hub_terminal", &kTerminal},
    {"hub_bowl", &kBowl},
    {"hub_cushion", &kCushion},
    {"hub_tally", &kTally},
    {"hub_plant", &kPlant},
    {"hub_passage_station", &kStation},
    {"hub_passage_observer", &kObserver},
    {"hub_passage_aula", &kAula},
    {"hub_compressor", &kCompressor},
    {"hub_bench", &kBench},
    {"hub_g5", &kG5},
    {"hub_gpus", &kGpus},
    {"hub_seals", &kSeals},
};
const std::size_t kHubObjectFrameCount = std::size(kHubObjectFrames);

}  // namespace game
