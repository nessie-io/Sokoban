#include "LevelData.h"
#include <algorithm>

// Legend: '#' wall, '.' goal, '~' water, 'L' lava, 'B' bush, 'D' door, '$' box,
// '@' player, '^' stairs up, 'v' stairs down, 'H' hole (drops box down),
// 'P' lift pad (launches box up), '_' void.
//
// [UPDATED] Each level now has a distinct Z-axis layout:
// - Level 1: Intro 2-floor puzzle (East upper chamber with LiftPad + Hole).
// - Level 2: Two separate Floor-1 spots + Lava-ringed goal on Floor 0 (Hole drop only).
// - Level 3: Lava-surrounded island on Floor 0 reached via a Floor-1 sky-bridge.
// - Level 4: Two separate Floor-1 hazard wings (Bush + Hole into Lava vault, LiftPad + Hole).
// - Level 5: 3-floor Z-tower (Floor 0, Floor 1, Floor 2) + Lava-ringed vault.
const std::vector<std::vector<std::string>>& getBuiltinLevelFloors(int levelNumber) {
    static const std::vector<std::vector<std::vector<std::string>>> data = {
        { // Level 1 (2 floors)
            { // floor 0
                "###D###############",
                "#..  #       #   ^#",
                "#..  # $$    # .  #",
                "#    #   ###      #",
                "#        #   # $ P#",
                "#    #       #    #",
                "###  #  #    ######",
                "# $    @  $  #_____",
                "#   ##  #    #_____",
                "##############_____",
            },
            { // floor 1
                "_____________######",
                "_____________#   v#",
                "_____________# H$ #",
                "_____________#    #",
                "_____________#   .#",
                "_____________#    #",
                "_____________######",
                "___________________",
                "___________________",
                "___________________",
            },
        },
        { // Level 2 (2 separate Floor-1 spots + Lava-ringed Floor-0 goal at (7,2))
            { // floor 0
                "#################",
                "#   #LLLLL#    ^#",
                "# ^ #L . L#  $  #",
                "#   #LLLLL#  .  #",
                "#         #   $P#",
                "#    @    #  .  #",
                "#   # B$        #",
                "#               #",
                "#               #",
                "######D##########",
            },
            { // floor 1 (West bridge over Lava + East upper room)
                "##########___####",
                "#        #___# v#",
                "# v $  H #___#  #",
                "#        #___#  #",
                "##########___# .#",
                "_____________#  #",
                "_____________####",
                "_________________",
                "_________________",
                "_________________",
            },
        },
        { // Level 3 (Lava-surrounded island on Floor 0 accessed across Floor-1 sky-bridge)
            { // floor 0
                "#################",
                "# ^  #    LLLLLL#",
                "#..    $  L  ^ L#",
                "#    #  ~ L $  L#",
                "### ###   L P  L#",
                "#   #  $  LLLLLL#",
                "# $ @           #",
                "#   #  ~      . #",
                "#   #    L      #",
                "#####D###########",
            },
            { // floor 1 (sky-bridge spanning over the Lava moat to the island stairs)
                "################_",
                "# v            #_",
                "#   #######  v #_",
                "#              #_",
                "#           .  #_",
                "#              #_",
                "################_",
                "_________________",
                "_________________",
                "_________________",
            },
        },
        { // Level 4 (2 separate Floor-1 hazard wings + Lava-ringed Floor-0 vault at (5,7))
            { // floor 0
                "#################",
                "# ^  #     #   ^#",
                "#..  # $   #    #",
                "#    # ###   B  #",
                "#  ~          P #",
                "#   #### #      #",
                "#  LLLLL # ## ###",
                "#  L . L #  $  @#",
                "#  LLLLL        #",
                "#####D###########",
            },
            { // floor 1 (West Bush+Hole wing + East Lift+Hole wing)
                "########___######",
                "# v    #___#   v#",
                "#  $   #___#    #",
                "#    B #___#   .#",
                "#    H #___#    #",
                "#      #___# H$ #",
                "#      #___######",
                "#    H #_________",
                "########_________",
                "_________________",
            },
        },
        { // Level 5 (3-floor Z-tower + Lava-ringed Floor-0 vault at (8,2))
            { // floor 0
                "##################",
                "#..  #LLLLL#    ^#",
                "# $  #L . L#     #",
                "#    #LLLLL#   P #",
                "#    #     # $   #",
                "#  @   ~         #",
                "#    #   B #######",
                "#    #           #",
                "######D###########",
            },
            { // floor 1
                "__################",
                "__#             v#",
                "__#H  $ H    .   #",
                "__#   #####  #   #",
                "__#          $ P #",
                "__#          ^   #",
                "__################",
                "__________________",
                "__________________",
            },
            { // floor 2 (top sky chamber)
                "___________#######",
                "___________#     #",
                "___________#  $H #",
                "___________#     #",
                "___________#  .  #",
                "___________# v   #",
                "___________#######",
                "__________________",
                "__________________",
            },
        },
    };
    const int idx = std::clamp(levelNumber, 1, static_cast<int>(data.size())) - 1;
    return data[static_cast<std::size_t>(idx)];
}
