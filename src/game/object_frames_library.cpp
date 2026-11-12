#include <iterator>

#include "object_frames.h"

namespace game {

namespace {

constexpr const char* kCatalogueRows[] = {
    "###########", "#....#....#", "#.+++#.+++#", "#....#....#",
    "###########", "#....#....#", "#.+++#.+++#", "#....#....#",
};
constexpr FrameStyle kCatalogue = {kCatalogueRows, 11, 8, 2, 0xA3A6, 0xE5EA, Border::Double, 2};
static_assert(engine::DialogBox::fits(kCatalogue));

// Il lucchetto a punto interrogativo; le borchie d'ottone sono quelle degli angoli del registro.
constexpr const char* kLedgerRows[] = {
    "....#####....", "...##...##...", "...#.....#...", "...#.....#...", "...#.....#...", ".+++++++++++.",
    "+++++...+++++", "++++.+++.++++", "++++++++.++++", "+++++++.+++++", "++++++.++++++", "++++++.++++++",
    "+++++++++++++", "++++++.++++++", "+++++++++++++", ".+++++++++++.",
};
constexpr FrameStyle kLedger = {kLedgerRows, 13, 16, 1, 0xB5D8, 0xB40D, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kLedger));

// I tre testimoni sono cartelli incorniciati: stessa cornice, ognuno col suo attrezzo.
// A, il Custode: il piumino con cui spolverava lo scaffale.
constexpr const char* kDusterRows[] = {
    "...#.#.#.#...", ".#.#######.#.", "..#########..", "#####.#.#####", ".###########.", "####.#.#.####",
    ".###########.", "..#########..", "...#######...", ".....+++.....", ".....+++.....", "......+......",
    "......+......", "......+......", "......+......", ".....+++.....",
};
constexpr FrameStyle kWitnessA = {kDusterRows, 13, 16, 1, 0xEE51, 0xAB88, Border::Double, 2};
static_assert(engine::DialogBox::fits(kWitnessA));

// B, l'Orologiaia: una clessidra, perché degli orari si ricorda tutto.
constexpr const char* kHourglassRows[] = {
    "#######", ".#+++#.", "..#+#..", "...#...", "..#.#..", ".#.+.#.", "#+++++#", "#######",
};
constexpr FrameStyle kWitnessB = {kHourglassRows, 7, 8, 2, 0xE56B, 0xF715, Border::Double, 2};
static_assert(engine::DialogBox::fits(kWitnessB));

// C, il Bibliotecario: la chiave con cui ha chiuso l'archivio.
constexpr const char* kKeyRows[] = {
    "...####..................", ".##....##................", "#..++++..#...............",
    "#.+....+.################", "#.+....+.################", "#..++++..#.........##.##.",
    ".##....##..........##.##.", "...####............##....", "...................##....",
};
constexpr FrameStyle kWitnessC = {kKeyRows, 25, 9, 1, 0xC65A, 0xC1C7, Border::Double, 2};
static_assert(engine::DialogBox::fits(kWitnessC));

// Dorsi di altezze diverse: le cime dei libri fanno la stessa merlatura del bordo.
constexpr const char* kSpinesRows[] = {
    "....###.................", "....###.........+++.....", "+++.###.........+++.....", "+++.###.+++.....+++.###.",
    "+++.###.+++.###.+++.###.", "+++.###.+++.###.+++.###.", "....###.+++.###.....###.", "+++.....+++.###.+++.....",
    "+++.###.....###.+++.###.", "+++.###.+++.....+++.###.", "+++.###.+++.###.+++.###.", "+++.###.+++.###.+++.###.",
    "+++.###.+++.###.+++.###.", "+++.###.+++.###.+++.###.", "........................", "########################",
};
constexpr FrameStyle kShelfNames = {kSpinesRows, 24, 16, 1, 0x99A8, 0x4C0A, Border::Jagged, 2};
static_assert(engine::DialogBox::fits(kShelfNames));

// Tutti alti uguali, così la cornice non dice niente sull'ordine: solo quello in mezzo è tirato fuori.
constexpr const char* kReorderRows[] = {
    "............++++............", "............####............", "............####............",
    "++++..++++..####..++++..++++", "####..####..#..#..####..####", "####..####..####..####..####",
    "####..####..####..####..####", "#..#..#..#..####..#..#..#..#", "####..####..####..####..####",
    "####..####..####..####..####", "####..####..####..####..####", "####..####..####..####..####",
    "####..####..####..####..####", "####..####........####..####", "............................",
    "++++++++++++++++++++++++++++",
};
constexpr FrameStyle kNameShelf = {kReorderRows, 28, 16, 1, 0x6417, 0xB40D, Border::Stepped, 2};
static_assert(engine::DialogBox::fits(kNameShelf));

// Il fermalibri è una valvola: il filamento acceso e il ronzio nel bordo che ondeggia.
constexpr const char* kTubeRows[] = {
    "....###....", "..##...##..", ".#.......#.", ".#..+++..#.", "#..+...+..#", "#..+...+..#",
    "#..+...+..#", "#...+.+...#", "#....+....#", "#.........#", ".#.......#.", ".#########.",
    ".#.#.#.#.#.", "###########", "..#.#.#.#..", "..#.#.#.#..",
};
constexpr FrameStyle kBookend = {kTubeRows, 11, 16, 1, 0x8DF5, 0xFCA6, Border::Wavy, 2};
static_assert(engine::DialogBox::fits(kBookend));

// Le palette ferme sull'ora del blackout, già scritta sull'orologio; la riga nera è la piega della paletta.
constexpr const char* kFlipRows[] = {
    "#######################", "#.....................#", "#.+++.+++.....+..+++..#", "#.+.+.+.+..+.++....+..#",
    "#.+.+.+++.....+..+++..#", ".......................", "#.+.+...+..+..+..+....#", "#.+++.+++.....+..+++..#",
    "#.....................#", "#######################", "...................#...", "...................#...",
    "...................#...", "...................####", "......................#", "......................#",
};
constexpr FrameStyle kClock = {kFlipRows, 23, 16, 1, 0xB3CA, 0xE6D5, Border::Dashed, 2};
static_assert(engine::DialogBox::fits(kClock));

// Il registro degli accessi: righe d'inchiostro e la macchia sull'ora che manca.
constexpr const char* kLogRows[] = {
    "################", "################", "#..#.########.##", "################",
    "#..#+++++###.###", "##+++++++++#####", "###+++++++.##.##", "####++#+++######",
    "#####+###+######", "#..#.###+##.####", "################", "################",
};
constexpr FrameStyle kLog = {kLogRows, 16, 12, 1, 0xE6D5, 0x3A55, Border::Wavy, 2};
static_assert(engine::DialogBox::fits(kLog));

// Il sigillo di ceralacca della nota, con il fulmine della corrente che manca.
constexpr const char* kNoteRows[] = {
    "....+++++....", "..+++++++++..", ".+++++++..++.", ".++++++..+++.", "++++++..+++++", "+++++......++",
    "+++++++..++++", "++++++..+++++", ".++++..+++++.", ".+++..++++++.", "..+++++++++..", "....+++++....",
    "...##...##...", "...##...##...", "..##.....##..", "..#.......#..",
};
constexpr FrameStyle kNote = {kNoteRows, 13, 16, 1, 0xE6D5, 0xC186, Border::Scroll, 2};
static_assert(engine::DialogBox::fits(kNote));

// La fessura d'ottone con il foglietto incastrato che spunta.
constexpr const char* kSlotRows[] = {
    "....++....", "....++....", "##########", "#...++...#", "##########", "##########", "#.#.##.#.#", "##########",
};
constexpr FrameStyle kReturnSlot = {kSlotRows, 10, 8, 2, 0xB40D, 0xE6D5, Border::Riveted, 2};
static_assert(engine::DialogBox::fits(kReturnSlot));

constexpr const char* kCartRows[] = {
    "##......................", ".#...+..++.+++.+.++..+..", ".#..++.+++.+++.+.++.++..", ".#..++.+++.+++.+.++.++..",
    ".#######################", ".#.....................#", ".#.+++.++.+.+++..++.+..#", ".#.+++.++.+.+++..++.+..#",
    ".#.+++.++.+.+++..++.+..#", ".#######################", ".#.....................#", "..###...............###.",
    ".#...#.............#...#", ".#.+.#.............#.+.#", ".#...#.............#...#", "..###...............###.",
};
constexpr FrameStyle kCart = {kCartRows, 24, 16, 1, 0xC44A, 0xB248, Border::Stepped, 2};
static_assert(engine::DialogBox::fits(kCart));

// Carta a modulo continuo: i fori del trascinamento e la perforazione nel bordo tratteggiato.
constexpr const char* kPrintoutRows[] = {
    "#################", "#.#.#+++++++#.#.#", "###.#########.###", "#.#.#+++++.##.#.#",
    "###.#########.###", "#.#.#++++++##.#.#", "###.#########.###", "#.#.#+++++++#.#.#",
    "###.#########.###", "#.#.#++++####.#.#", "###.#########.###", "#.#.#+++++++#.#.#",
    "###.#########.###", "#.#.#+++++.##.#.#", "###.#########.###", "#################",
};
constexpr FrameStyle kInstructions = {kPrintoutRows, 17, 16, 1, 0xF7BE, 0x8411, Border::Dashed, 2};
static_assert(engine::DialogBox::fits(kInstructions));

// La molletta viola col personaggino: i denti del pettine sono anche quelli del bordo.
constexpr const char* kClipRows[] = {
    "..+....+..", "..++++++..", "..+.++.+..", "..++++++..", "##########", "##########", "##########", "#.#.#.#.#.",
};
constexpr FrameStyle kClip = {kClipRows, 10, 8, 2, 0x9297, 0xEF7D, Border::Jagged, 2};
static_assert(engine::DialogBox::fits(kClip));

// Il libro di Ars Nouveau: copertina viola e steli dorati intrecciati.
constexpr const char* kSpellbookRows[] = {
    "##############", "#++++++++++++#", "#++##++++##++#", "#+#++#++#++#+#", "#+#+#++++#+#+#",
    "#+#++#++#++#+#", "#++#++##++#++#", "#+++#+##+#+++#", "#++++####++++#", "#+++++##+++++#",
    "#++##+##+##++#", "#+++######+++#", "#+++++##+++++#", "##############",
};
constexpr FrameStyle kSpellbook = {kSpellbookRows, 14, 14, 1, 0xDDAE, 0x9A5A, Border::Scroll, 2};
static_assert(engine::DialogBox::fits(kSpellbook));

}  // namespace

const ObjectFrame kLibraryObjectFrames[] = {
    {"library_catalogue", &kCatalogue},
    {"library_black_ledger", &kLedger},
    {"library_witness_a", &kWitnessA},
    {"library_witness_b", &kWitnessB},
    {"library_witness_c", &kWitnessC},
    {"library_shelf_names", &kShelfNames},
    {"library_name_shelf", &kNameShelf},
    {"library_bookend", &kBookend},
    {"library_clock", &kClock},
    {"library_log", &kLog},
    {"library_note", &kNote},
    {"library_return_slot", &kReturnSlot},
    {"library_cart", &kCart},
    {"library_instructions", &kInstructions},
    {"bia_clip", &kClip},
    {"library_spellbook", &kSpellbook},
};
const std::size_t kLibraryObjectFrameCount = std::size(kLibraryObjectFrames);

}  // namespace game
