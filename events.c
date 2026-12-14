#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "braminar.h"

extern int random_number(int limit);
extern int read_key(void);
extern bool read_line(char* buffer, size_t size);
extern int read_choice(const char* choices);
extern bool read_integer(int* value);
extern bool wait_for_key(void);
extern int ask_yes_no(const char* question);

extern bool fight_monster(Player* player, Monster monster);
extern bool event_combat(Player* player);
extern bool fight_mad_king(Player* player);
extern bool fight_dragon(Player* player);
extern bool fight_gate_creature(Player* player);
extern bool fight_anthrax(Player* player);

extern bool event_town(Player* player, bool city);

static bool castle_dungeon(Player* player)
{
    puts("You enter the dungeon...");
    puts("It is dark and creepy down here.  There are rats & chains everywhere.");
    puts("You find a few gold pieces on the floor.");
    player->gold += random_number(10) + 1;
    if (random_number(100) + 1 < 19) {
        puts("You are overwhelmed by the smell.");
        player->hit_points -= 0.1;
    }
    if (random_number(100) + 1 < 6 && !player->staff_of_aviatar) {
        puts("You find the Staff of Aviatar!");
        player->staff_of_aviatar = true;
    }
    if (random_number(100) + 1 < 11) {
        int males = random_number(5) + 1;
        printf("You find %d male servants.\n", males);
        player->male_servants += males;
    }
    if (random_number(100) + 1 < 4) {
        puts("You find a vial of poison!");
        ++player->poison;
    }
    if (random_number(100) + 1 < 13) {
        puts("The door closes shut on the dungeon!");
        if (player->male_servants + player->female_servants > 0 || player->daggers > 0) {
            puts("You manage to escape with the help of a dagger or your servants.");
        } else {
            puts("You cannot escape!  You starve.");
            player->hit_points = 0;
        }
    }
    return true;
}

static bool castle_throne(Player* player)
{
    puts("You spot a large chest of gold at the throne. Press: 1 / = \\ H  keys in that ");
    puts("sequence to simulate grabbing gold & putting it in a bag.  A mistyped key =");
    puts("dropped gold.  Don't make too much noise, or the King will hear you and enter");
    puts("the room!  Space bar = leave the room.");
    int progress = 0;
    int noise = 0;
    bool leave = false;
    do {
        int ch = read_key();
        if (ch == EOF) {
            return false;
        }
        ch = toupper((unsigned char)ch);
        if (ch == ' ') {
            puts("You leave.");
            leave = true;
        } else {
            const char* sequence = "1/=\\H";
            const char* key = ch == '\0' ? NULL : strchr(sequence, ch);
            if (key != NULL) {
                if (progress == key - sequence) {
                    ++progress;
                } else {
                    puts("You drop some gold.");
                    noise += random_number(3) + 1;
                }
            }
        }
        if (progress == 5) {
            puts("Got some gold.");
            player->gold += random_number(8) + 1;
            progress = 0;
        }
        ++noise;
    } while (!leave && noise <= 15);
    if (noise > 15) {
        puts("The Mad King rushes at you!");
        return fight_mad_king(player);
    }
    return true;
}

static bool castle_galley(Player* player)
{
    static const char* const visions[] = {
        "You see the Staff of Aviatar in the wizard's home.",
        "You see the Staff of Aviatar in the gnome's trunk.",
        "You see the Staff of Aviatar in the grass hut.",
        "You see the Staff of Aviatar in the Mad King's dungeon.",
        "You see the Staff of Aviatar in a flowing river.",
        "You see the Talisman of Braminar in a flowing river.",
        "You see the Talisman of Braminar in the galley of the Dark Castle.",
    };
    puts("You enter the galley.  The kitchen is in bad shape.");
    int choice = ask_yes_no("You discover a crystal ball on the table. Gaze into it?");
    if (choice == EOF) {
        return false;
    }
    if (choice == 'Y') {
        int vision = random_number(100) + 1;
        puts(vision <= 14 ? visions[(vision - 1) / 2] : "You see nothing.");
    }
    if (random_number(100) + 1 < 9 && !player->talisman_of_braminar) {
        puts("You find the Talisman of Braminar!");
        player->talisman_of_braminar = true;
    }
    int food = random_number(200);
    printf("You find %d food.\n", food);
    player->food += food;
    if (random_number(100) + 1 < 36) {
        puts("Some of your servants fall down pits in the floor!");
        player->male_servants /= 2;
        player->female_servants /= 2;
    }
    return true;
}

static bool event_dark_castle(Player* player)
{
    int choice = ask_yes_no("\nYou come upon the Dark Castle of the Mad King.  Enter?");
    if (choice == EOF) {
        return false;
    }
    if (choice == 'N') {
        puts("You continue on.");
        return true;
    }
    if (random_number(100) + 1 < 26) {
        puts("As you enter, you see ghost minstrels playing music!");
        if (random_number(100) + 1 < player->level + 25) {
            puts("You flee in fear of your life!");
            return wait_for_key();
        }
    }
    puts("You may enter the (D)ungeon, (T)hrone room, or (G)alley.");
    choice = read_choice("DTG");
    if (choice == EOF) {
        return false;
    }
    bool result = choice == 'D' ? castle_dungeon(player)
        : choice == 'T' ? castle_throne(player) : castle_galley(player);
    return result && wait_for_key();
}

static bool event_enchanted_forest(Player* player)
{
    puts("\nYou come upon an enchanted forest.  Enter?");

    int ch;
    do {
        printf("(Y/N) ");
        ch = read_key();
        if (ch == EOF) {
            return false;
        }
        ch = toupper((unsigned char)ch);
        putchar('\n');
    } while (ch != 'Y' && ch != 'N');
    if (ch == 'N') {
        puts("You move on.");
        return true;
    }

    bool output = false;

    if (random_number(100) + 1 < player->level + 5) {
        output = true;
        puts(player->gender == 'M'
             ? "You are confronted by a beautiful female nymph."
             : "You are confronted by an attractive male nymph.");
        puts("The nymph is luring you deep into the forest.");
        if (random_number(100) + 1 < 50 + 2 * player->level) {
            puts("but you resist & the nymph disappears.");
        } else {
            puts("& you follow.  You are lost in La La Land.");
            // Reduce hitpoints and level
            int remaining_hitpoints = random_number(7) + 3;
            if (player->hit_points > remaining_hitpoints) {
                player->hit_points = remaining_hitpoints;
            }
            if (player->level > 1) {
                --player->level;
            }
            return wait_for_key();
        }
    }

    if (player->hit_points > 0 && player->ring_power == 0) {
        output = true;
        puts("The elven folk come out and greet you.");
        puts("They give you food for everyone in your party.");
        player->food += player->male_servants + player->female_servants + 1;
        if (!player->good_looks) {
            puts("The elves also cure your ugliness.");
            player->good_looks = true;
        }
        if (random_number(100) + 1 < 21) {
            puts("A good faerie appears to wish you well on your quest.");
            if (player->plague > 0) {
                puts("She cures you of the plague.");
                player->plague = 0;
            } else {
                puts("She restores all your hit points.");
                if (player->hit_points < player->level * 10) {
                    player->hit_points = player->level * 10;
                }
            }
        }
    }

    if (!output) {
        puts("You encounter nothing out of the ordinary.");
    }

    return wait_for_key();
}

static bool event_overlords_keep(Player* player)
{
    puts("\nYou find the Overlord's Keep.");
    if (player->level < 20 || !player->staff_of_aviatar) {
        puts("You need the Staff of Aviatar and must be at least level 20 to attack.");
    } else {
        int choice = ask_yes_no("Use the Staff of Aviatar to attack?");
        if (choice == EOF) {
            return false;
        }
        if (choice == 'Y') {
            char command[6];
            puts("Please type the Prime Command (in caps):");
            if (!read_line(command, sizeof(command))) {
                return false;
            }
            if (strcmp("     ", player->prime_command) != 0 && strcmp(command, player->prime_command) == 0) {
                puts("Suddenly, the staff glows with great power!");
                player->final_assault_ready = true;
            } else {
                puts("The staff doesn't like rookie users.  ");
                puts("It disappears from your hands.");
                player->staff_of_aviatar = false;
            }
        }
    }
    return wait_for_key();
}

static bool event_flowing_river(Player* player)
{
    static const char* visions[] = {
        "An attractive tavern patron following you.",
        "A deity watching over a hollow tree home.",
        "A monstrous beast waiting in a pentacle",
        "A needed treasure in the gnome's trunk",
        "Your servants dying of starvation",
        "Your hair turning magenta!",
        "You as the King of Braminar!",
        "A deity giving you a box of Duncin' Doughnuts",
        "Your servants coming down with chickenpox",
        "An old hermit admiring your female servants",
        "You defeating anything, while wearing a gold ring.",
        "A market that sells food very cheap",
        "The Mad King slaying you.",
        "Your troops fighting the Overlord's troops",
        "Your servants turning into demons",
        "You changing sex when you pass through a waterfall.",
        "A giant hamburger chasing you around.",
        "A trapdoor in the Holiday Out hotel",
        "A magical sword that kills goblins",
        "The Overlord wearing your outfit!"
    };

    puts("\nYou come upon a flowing river.  Gaze into it?");
    printf("(Y/N) ");
    int choice = read_choice("YN");
    if (choice == EOF) {
        return false;
    }
    putchar('\n');
    if (choice == 'N') {
        puts("You move on.");
        return true;
    }

    puts("You see the vision of:");
    printf("     %s\n", visions[random_number(20)]);
    int staff_roll = random_number(100) + 1;
    if (!player->staff_of_aviatar && staff_roll < 10) {
        puts("You spot the Staff of Aviatar in the river & get it!");
        player->staff_of_aviatar = true;
    }
    int talisman_roll = random_number(100) + 1;
    if (!player->talisman_of_braminar && talisman_roll < 6) {
        puts("You spot the Talisman of Braminar & get it!");
        player->talisman_of_braminar = true;
    }
    if (random_number(100) + 1 < 26) {
        puts("A group of Troglodytes jump out of the river "
             "& their champion attacks you!");
        Monster monster = {"Troglodyte", 11, 0};
        return fight_monster(player, monster);
    }
    return wait_for_key();
}

static bool event_hollow_tree(Player* player)
{
    puts("\nYou come up to a hollow tree with a door.  Enter?");
    int ch;
    do {
        printf("(Y/N) ");
        ch = read_key();
        if (ch == EOF) {
            return false;
        }
        ch = toupper((unsigned char)ch);
        putchar('\n');
    } while (ch != 'Y' && ch != 'N');
    if (ch == 'N') {
        puts("You move on.");
        return wait_for_key();
    }

    if (random_number(100) + 1 < 56) {
        puts("Inside is a little gnome smoking a pipe.");
        puts("There is a kettle of stew over a fire, and a large");
        puts("wooden trunk next to the wall.");
        int food = random_number(6) + 3;
        printf("The gnome greets you and gives you %d food.\n\n", food);
        player->food += food;
        if (player->hit_points < player->level * 10) {
            int healing = random_number(5) + 1;
            printf("The gnome gives you an ointment that cures %d hit points\n", healing);
            player->hit_points += healing;
        }
    } else {
        puts("No one seems to be home.");
        puts("There is a kettle of stew over a fire, and a large");
        puts("wooden trunk next to the wall.");
        puts("\nYou may (S)teal food, (T)ake from trunk or (L)eave.");
        int choice = read_choice("STL");
        if (choice == EOF) {
            return false;
        }
        if (choice == 'S') {
            int food = random_number(100) + 1;
            printf("You steal %d food.\n", food);
            player->food += food;
        } else if (choice == 'T') {
            switch (random_number(4) + 1) {
            case 1:
                puts("You find some arrows!");
                player->arrows += random_number(20) + 1;
                break;
            case 2:
                puts("You find some medicine!");
                player->medicine += random_number(10) + 1;
                break;
            case 3:
                if (!player->staff_of_aviatar) {
                    puts("You find the Staff of Aviatar!");
                    player->staff_of_aviatar = true;
                } else {
                    puts("You find some medicine!");
                    player->medicine += random_number(10) + 1;
                }
                break;
            case 4:
                puts("You release a Rune Guardian which comes out and burns you!");
                player->hit_points -= random_number(5) + 1;
                break;
            }
        }
    }
    return wait_for_key();
}

static bool event_grass_hut(Player* player)
{
    int occupied = random_number(100) + 1;
    printf("\nYou come upon a grass hut.  %s\n",
           occupied > 50 ? "You hear sounds from within." : "All is silent within.");
    int choice = ask_yes_no("Will you enter?");
    if (choice == EOF) {
        return false;
    }
    if (choice == 'N') {
        puts("You move on.");
        return wait_for_key();
    }
    if (occupied > 50) {
        int occupant = random_number(3) + 1;
        if (occupant == 1) {
            choice = ask_yes_no("You discover an old man in the corner.  He looks ill.  Try to cure him?");
            if (choice == EOF) {
                return false;
            }
            if (choice == 'Y') {
                if (player->medicine > 0) {
                    puts("You give him some medicine.");
                    --player->medicine;
                } else {
                    puts("You try to comfort him.");
                }
                puts("The old man seems better.");
            }
        } else if (occupant == 2) {
            choice = ask_yes_no("You find a hungry little puppy in the room.  Share some of your food?");
            if (choice == EOF) {
                return false;
            }
            if (choice == 'Y') {
                if (player->food > 0) {
                    --player->food;
                    puts("You feed the puppy.  It is grateful.");
                } else {
                    puts("You have no food, so you pet the puppy.");
                }
            }
        } else {
            puts("You run into an old hermit with a");
            puts("dragon.  He says if you can beat the dragon,");
            choice = ask_yes_no("he will double your possessions.  Do it?");
            if (choice == EOF) {
                return false;
            }
            if (choice == 'Y') {
                if (!fight_dragon(player)) {
                    return false;
                }
                if (player->hit_points > 0) {
                    if (random_number(100) + 1 < 21) {
                        if (player->female_servants > 0) {
                            int females = random_number(10) + 1;
                            if (females > player->female_servants) {
                                females = player->female_servants;
                            }
                            player->female_servants -= females;
                            printf("The hermit disappears with %d of your female servants!\n", females);
                        } else {
                            puts("The hermit tries to steal your female servants but you do not have any!");
                        }
                    } else {
                        puts("All your possessions are doubled!");
                        player->male_servants *= 2;
                        player->female_servants *= 2;
                        player->gold *= 2;
                        player->food *= 2;
                        player->medicine *= 2;
                        player->poison *= 2;
                        player->swords *= 2;
                        player->bows *= 2;
                        player->arrows *= 2;
                        player->daggers *= 2;
                    }
                }
            } else {
                choice = ask_yes_no("Kill the hermit?");
                if (choice == EOF) {
                    return false;
                }
                if (choice == 'Y') {
                    puts("You kill the hermit & the dragon attacks!");
                    if (!fight_dragon(player)) {
                        return false;
                    }
                }
            }
        }
    } else {
        int find = random_number(9) + 1;
        switch (find) {
        case 1:
            puts("You find a rusty old sword.");
            ++player->swords;
            break;
        case 2:
            puts("You find a quiver of arrows.");
            player->arrows += 12;
            break;
        case 3: {
            int staff_roll = random_number(100) + 1;
            if (!player->staff_of_aviatar && staff_roll < 5) {
                puts("You find the Staff of Aviatar!");
                player->staff_of_aviatar = true;
            } else {
                puts("You find nothing.");
            }
            break;
        }
        case 4: {
            int gold = random_number(25) + 1;
            printf("You find %d gold pieces.\n", gold);
            player->gold += gold;
            break;
        }
        case 5:
            puts("You find a female servant.");
            ++player->female_servants;
            break;
        case 6:
            puts("You find a male servant.");
            ++player->male_servants;
            break;
        case 7:
            puts("You discover a bow.");
            ++player->bows;
            break;
        case 8:
            puts("You discover an astral gate inside!");
            if (random_number(100) + 1 <= 12) {
                puts("A creature comes through the gate.");
                if (!fight_gate_creature(player)) {
                    return false;
                }
            } else {
                puts("The gate closes.");
            }
            break;
        case 9:
            puts("You find nothing.");
            break;
        }
    }
    return wait_for_key();
}

static bool event_sick_servants(Player* player)
{
    if (player->male_servants + player->female_servants > 0) {
        static const char* const diseases[] = {
            "the plague", "smallpox", "chickenpox", "turkey pox", "leprosy",
            "old-timer's disease", "a fatal cold", "bubonic plague", "scarlet fever", "the flu"
        };
        int sick_males = random_number(10) + 1;
        if (sick_males > player->male_servants) {
            sick_males = player->male_servants;
        }
        int sick_females = random_number(10) + 1;
        if (sick_females > player->female_servants) {
            sick_females = player->female_servants;
        }
        printf("\n%d male and %d female servants have come down with %s.\n",
               sick_males, sick_females, diseases[random_number(10)]);
        if (player->medicine <= 0) {
            puts("Unfortunately you do not have any medicine.");
        }
        int cured_males = 0;
        if (sick_males > 0 && player->medicine > 0) {
            printf("How many males to cure? ");
            if (!read_integer(&cured_males)) {
                return false;
            }
            if (cured_males > player->medicine) {
                cured_males = player->medicine;
            }
            if (cured_males > sick_males) {
                cured_males = sick_males;
            }
            player->medicine -= cured_males;
        }
        player->male_servants -= sick_males - cured_males;

        int cured_females = 0;
        if (sick_females > 0 && player->medicine > 0) {
            printf("How many females to cure? ");
            if (!read_integer(&cured_females)) {
                return false;
            }
            if (cured_females > player->medicine) {
                cured_females = player->medicine;
            }
            if (cured_females > sick_females) {
                cured_females = sick_females;
            }
            player->medicine -= cured_females;
        }
        player->female_servants -= sick_females - cured_females;
        puts("Any not cured servants pass away.");
    } else {
        puts("\nThere seems to be a bug going around.");
    }
    return wait_for_key();
}

static bool event_statue_of_pan(Player* player)
{
    static const char* const questions[20][4] = {
        {"What does the Harkonen frog taste like?", "Spinach", "Orange sherbet", "Guacamole dip"},
        {"What size underwear does Zeus wear?", "35 Large", "85 Large", "None"},
        {"What does the \"Du Lake\" stand for in Launcelot Du Lake's Name?", "Shake 'n Bake", "Wake the Rake", "Do Lake: 1 to 5"},
        {"What is the Meaning of Life?", "Hamburgers", "Doughnuts", "None of the Above"},
        {"How much weight can an unladen swallow bear?", "2 oz.", "3 lbs.", "1.2 tons"},
        {"How much weight can an unladen bear swallow?", "2 oz.", "3 lbs.", "1.2 tons"},
        {"Why did the monkey fall out of the tree?", "He was dead.", "87 income taxes.", "He saw Helen Reddy"},
        {"What does Cthulhu mean?", "Octopus head", "Trouble", "The spotted-tick flu"},
        {"Apollo's Sun Chariot really runs on?", "Un-leaded", "rubber-bands", "pedal-power"},
        {"What are Aphrodite's measurements?", "35\" 23\" 34\"", "37\" 20\" 30\"", "48\" 16\" 24\""},
        {"One of the direct descendants of Athena is?", "Joan Collins", "Ethel Merman", "Miss Piggy"},
        {"What will cause a cyclops to run in terror?", "Helen Reddy", "NutraSweet", "Bifocals"},
        {"Why does HADES let no one leave the Underworld?", "It's a One-way Trip", "He needs friends.", "Why not?"},
        {"Why is Hermes so fast?", "Caffeine", "Adidas", "He uses UPS"},
        {"Why does Pan play the flute?", "His Sax is broke", "His Tuba is broke", "cause it's there."},
        {"What does Poseidon fear about the land?", "Yuppies", "McDonald's", "Helen Reddy"},
        {"What one item will send Lolth back to her Plane?", "Underoos", "Raid", "Taxes"},
        {"What was Thor's hammer constructed from?", "Used auto parts", "Metal alloy", "Chicken parts"},
        {"Who invented the first hamburger?", "Cleavon Little", "Ernest Borgnine", "Howdy Doody"},
        {"What is the favorite food of Eganiod moose birds?", "Duncin' Doughnuts", "Snickers", "Granola Dipps"}
    };
    puts("\nYou find a Statue of Pan.  Approach the statue?");
    printf("(Y/N) ");
    int choice = read_choice("YN");
    if (choice == EOF) {
        return false;
    }
    if (choice == 'N') {
        puts("You move on.");
        return true;
    }
    const char* const* question = questions[random_number(20)];
    puts("The statue suddenly animates & asks you the following riddle.");
    printf("\n%s\n\n", question[0]);
    for (int i = 1; i <= 3; ++i) {
        printf("%d - %s\n", i, question[i]);
    }
    puts("Choose (1,2,3): ");
    choice = read_choice("123");
    if (choice == EOF) {
        return false;
    }
    int answer = random_number(3) + 1;
    if (choice - '0' == answer) {
        puts("You guessed right!");
        for (int i = 0; i < 5; ++i) {
            player->prime_command[i] = (char)('A' + random_number(26));
        }
        player->prime_command[5] = '\0';
        printf("The Prime Command is %s.\n", player->prime_command);
        puts("Remember it!");
    } else {
        printf("Nope.  The answer is #%d.  The statue disappears.\n", answer);
    }
    return wait_for_key();
}

static bool event_storm(Player* player)
{
    static const char* const storms[] = {
        "A rainstorm comes.", "A hailstorm comes.", "A snowstorm comes.",
        "A windstorm comes.", "A tornado comes.", "A hurricane comes.",
        "A monsoon comes.", "A tidal wave comes."
    };
    puts("\nWhile you are walking along, the weather suddenly changes.");
    int storm = random_number(8) + 1;
    puts(storms[storm - 1]);
    puts("Will you take shelter?  (Choose no to move on.)");
    printf("(Y/N) ");
    int choice = read_choice("YN");
    if (choice == EOF) {
        return false;
    }
    if (choice == 'Y') {
        puts("You and your servants take shelter.");
        printf("Waiting for storm to pass.");
        int seconds = storm * (random_number(5) + 1);
        for (int i = 0; i < seconds; ++i) {
            fflush(stdout);
            struct timespec delay = {0, 500000000};
            nanosleep(&delay, NULL);
            putchar('.');
        }
        puts("The storm is gone.");
    } else if (storm >= 2 && storm <= 7) {
        puts("You may have lost some servants in the storm.");
        player->male_servants -= random_number(5) + 1;
        player->female_servants -= random_number(5) + 1;
        if (player->male_servants < 0) {
            player->male_servants = 0;
        }
        if (player->female_servants < 0) {
            player->female_servants = 0;
        }
    } else if (storm == 8) {
        puts("All servants & food are lost.");
        player->male_servants = 0;
        player->female_servants = 0;
        player->food = 0;
    }
    return wait_for_key();
}

static void drink_laboratory_potion(Player* player)
{
    static const char* const colors[] = {"Black", "Brown", "Blonde", "Red", "Blue", "White", "Orange", "Plaid"};

    switch (random_number(11) + 1) {
    case 1:
        puts("You drop a level.");
        if (player->level > 1) {
            --player->level;
        }
        break;
    case 2:
        puts("You are raised 2 levels!");
        player->level += 2;
        break;
    case 3:
        player->hair_color = colors[random_number(8)];
        printf("Your hair turns %s!\n", player->hair_color);
        break;
    case 4:
        puts("You burp a purple cloud, that turns all your servants into gremlins that flee.");
        player->male_servants = 0;
        player->female_servants = 0;
        break;
    case 5:
        puts("That bottle was marked ZOMBIE URINE SAMPLE.");
        break;
    case 6:
        puts("10 hit points are restored.");
        player->hit_points += 10;
        break;
    case 7:
        puts("This potion negates all servant ills until you die!");
        player->illness_protection = true;
        break;
    case 8:
        puts("You can charm the next dragon you meet!");
        ++player->dragon_charm;
        break;
    case 9:
        puts("You are cured of the plague!");
        player->plague = 0;
        break;
    case 10:
        puts("This was the charisma elixir that cancels ugliness.");
        player->good_looks = true;
        break;
    case 11:
        puts("It was water.");
        break;
    }
}

static bool event_thicket(Player* player)
{
    int choice = ask_yes_no("\nYou come up to a thicket in the woods.  Enter?");
    if (choice == EOF) {
        return false;
    }
    if (choice == 'N') {
        puts("You proceed on.");
        return true;
    }
    puts("You enter, and find that it is a musky, dark home for ");
    puts("someone.  It seems to be a laboratory.");
    int roast = random_number(8) + 1;
    printf("You see a %d-pound roast cooking over a fire.\n", roast);
    if (random_number(100) + 1 < 51) {
        puts("Suddenly, a wizard appears in the room!");
        puts("It is Anthrax, the evil wizard!  He doesn't like");
        puts("visitors!");
        if (!fight_anthrax(player)) {
            return false;
        }
    }
    if (player->hit_points <= 0) {
        return wait_for_key();
    }
    player->food += roast * 10;
    puts("You snag up on the roast & some wine.");
    int males = random_number(60) + 1;
    int females = random_number(60) + 1;
    int gold = random_number(250) + 1;
    puts("In compartments in the back, you discover:");
    printf("     %d male servants\n     %d female servants\n     %d gold pieces\n\n", males, females, gold);
    player->male_servants += males;
    player->female_servants += females;
    player->gold += gold;
    int staff_roll = random_number(100) + 1;
    if (staff_roll < 5 && !player->staff_of_aviatar) {
        puts("You trip over and find the Staff of Aviatar!");
        player->staff_of_aviatar = true;
    }
    if (random_number(100) + 1 < 26) {
        int potions = random_number(5) + 1;
        char question[80];
        snprintf(question, sizeof(question), "You find %d potions.  Try them?", potions);
        choice = ask_yes_no(question);
        if (choice == EOF) {
            return false;
        }
        if (choice == 'Y') {
            struct timespec quarter_second = {0, 250000000};
            for (int i = 1; i <= potions; ++i) {
                printf("Drinking potion #%d", i);
                for (int dot = 0; dot < 4; ++dot) {
                    putchar('.');
                    fflush(stdout);
                    nanosleep(&quarter_second, NULL);
                }
                drink_laboratory_potion(player);
            }
        }
    }
    if (random_number(100) + 1 < 11) {
        choice = ask_yes_no("As you leave, you discover a pentacle on the floor.  Step in it?");
        if (choice == EOF) {
            return false;
        }
        if (choice == 'Y') {
            switch (random_number(5) + 1) {
            case 1:
                puts("You suddenly see a golden ring materialize on your hand!");
                player->ring_power = 5;
                break;
            case 2:
                puts("A freezing wind overtakes you & knocks you out of the pentacle.");
                player->hit_points -= 15;
                break;
            case 3:
                puts("From a cloudy haze, a giant clawed arm reaches & throws a pie in your face.");
                break;
            case 4:
                puts("Suddenly, a figure forms in the pentacle.");
                if (!fight_gate_creature(player)) {
                    return false;
                }
                break;
            case 5:
                puts("A bright light forms in the pentacle. It raises you two levels and gives");
                puts("you the Staff of Aviatar!");
                player->level += 2;
                player->staff_of_aviatar = true;
                break;
            }
        }
    }
    return wait_for_key();
}

static bool event_gypsy_camp(Player* player)
{
    static const char* advice[] = {
        "Beasts from pentacles guard their pendants!",
        "Beware pickpockets in the village!",
        "Someone may poison your drink at the tavern!",
        "Better bedding means better healing!",
        "Rats plague the man with no male servants!",
        "Many bargains are found at the city market.",
        "Beware the Ring of Doom!  It will seduce you!",
        "Drow elves will destroy your bows & arrows!",
        "If you run from battle, own a horse and cart!",
        "The wizard can give you the plague!",
        "The Staff of Aviatar may be with the wizard.",
        "Beware of pentacles!",
        "Feed a puppy and you may be rewarded.",
        "The hermit may betray you!",
        "The guru can remove the Ring of Doom.",
        "Bad weather kills servants.",
        "Drop no gold from the Mad King's chest.",
        "A nymph may win your heart in the forest.",
        "Don't use the Staff of Aviatar without the Prime Command.",
        "Don't piss on a spark plug!",
        "Beware, the divine beings watch you.",
        "The Talisman of Braminar may be in the river.",
        "Pan will tell you the Prime Command.",
        "Don't stay at a brawl if you're low on hit points.",
        "Cure ugliness before you become King!",
        "Don't accumulate too many servants.",
        "The Ring of Doom will aid you in battle.",
        "The wizard hoards servants and gold.",
        "Never moon a Tarkanian Butt-Biter.",
        "Watch out for sheep that carry prophylactics.",
        "Listen for the Mad King sneaking up on you.",
        "Enter no dungeon without a dagger.",
        "Seek the crystal ball in the galley.",
        "The Mad King is crazy, but very strong.",
        "You may find poison in the Mad King's dungeon.",
    };
    int choice = ask_yes_no("\nYou come upon a wandering gypsy camp.  Enter?");
    if (choice == EOF) {
        return false;
    }
    if (choice == 'N') {
        puts("You move on.");
        return true;
    }
    puts("One thin-looking man offers you a game of Dagger's Hand.");
    puts("(This is where you put your hand down on a board, and you");
    puts("stab a dagger between each finger.  If it hits your hand,");
    puts("you lose.  Each round, you put in a gold piece.)");
    choice = ask_yes_no("Play the game?");
    if (choice == EOF) {
        return false;
    }
    if (choice == 'Y' && player->gold > 0) {
        int pot = 0;
        struct timespec delay = {0, 500000000};
        while (player->gold > 0) {
            puts("You ante.");
            --player->gold;
            pot += 2;
            nanosleep(&delay, NULL);
            printf("You go...");
            if (random_number(100) + 1 < 16) {
                puts("Ouch!   You hit a finger.");
                player->hit_points -= 0.4;
                puts("You lose.");
                break;
            }
            puts("You made it.");
            nanosleep(&delay, NULL);
            printf("He goes...");
            if (random_number(100) + 1 < 16) {
                puts("Ouch!  He hit a finger.");
                player->gold += pot;
                puts("You win!");
                break;
            }
            puts("He made it.");
            nanosleep(&delay, NULL);
            if (player->gold == 0) {
                puts("You ran out of money.");
            }
        }
        if (!wait_for_key()) {
            return false;
        }
    } else if (player->gold <= 0) {
        puts("You have insufficient funds.");
    }
    puts("\nOn your way out, you discover a fortune teller.");
    puts("The old lady says, \"10 gold buys good advice.\"");
    choice = ask_yes_no("Will you buy some advice?");
    if (choice == EOF) {
        return false;
    }
    if (choice == 'Y') {
        if (player->gold >= 10) {
            puts(advice[random_number(35)]);
            player->gold -= 10;
        } else {
            puts("You do not have enough gold. The old lady bops you on the nose!");
        }
    }
    return wait_for_key();
}

static bool event_mountain_trail(Player* player)
{
    int choice = ask_yes_no("\nYou come upon a mountain trail.  Climb it?");
    if (choice == EOF) {
        return false;
    }
    if (choice == 'N') {
        puts("You move on.");
    } else {
        puts("At the top, there is an old guru.  He looks up from his");
        choice = ask_yes_no("meditation and says, \"Do you seek the powers of good?\"");
        if (choice == EOF) {
            return false;
        }
        if (choice == 'Y') {
            if (player->staff_of_aviatar) {
                puts("Your staff disappears.");
                player->staff_of_aviatar = false;
            }
            puts("The ring disappears from around your finger.");
            player->ring_power = 0;
        }
    }
    return wait_for_key();
}

static bool event_empty_tree(Player* player)
{
    int deed = ' ';
    if (random_number(100) + 1 < 51) {
        int choice = ask_yes_no("\nYou come up to a hollow tree with a door.  Enter?");
        if (choice == EOF) {
            return false;
        }
        if (choice == 'Y') {
            puts("No one seems to be home.");
            puts("There is a kettle of stew over a fire, and a large");
            puts("wooden trunk next to the wall.");
            puts("\nYou may (S)teal food, (T)ake from trunk or (L)eave.");
            deed = read_choice("STL");
            if (deed == EOF) {
                return false;
            }
        }
    } else {
        puts("\nYou come upon a grass hut.  You hear sounds from within.");
        int choice = ask_yes_no("Will you enter?");
        if (choice == EOF) {
            return false;
        }
        if (choice == 'Y') {
            bool old_man = random_number(2) == 0;
            choice = ask_yes_no(old_man
                ? "You discover an old man in the corner.  He looks ill.  Try to cure him?"
                : "You find a hungry little puppy in the room.  Share some of your food?");
            if (choice == EOF) {
                return false;
            }
            deed = choice == 'Y' ? 'L' : 'S';
            if (choice == 'Y') {
                if (old_man) {
                    if (player->medicine > 0) {
                        puts("You give him some medicine.");
                        --player->medicine;
                    } else {
                        puts("You try to comfort him.");
                    }
                    puts("The old man seems better.");
                } else if (player->food > 0) {
                    --player->food;
                    puts("You feed the puppy.  It is grateful.");
                } else {
                    puts("You have no food, so you pet the puppy.");
                }
            }
        }
    }
    if (deed == 'S' || deed == 'T') {
        puts("You suddenly hear a big booming voice say,");
        puts("\"All right!  I saw that!\"  You realize that");
        puts("a deity was watching your act.");
        puts("\"For that, I drop you down a level!\"");
        if (player->level > 1) {
            --player->level;
        }
    } else if (deed == 'L') {
        puts("A bright light fills the room & you are confronted by a");
        puts("deity.  He says, \"Good job.  Here's a reward for your good deed.\"");
        switch (random_number(5) + 1) {
        case 1:
            puts("A dozen male servants.");
            player->male_servants += 12;
            break;
        case 2:
            puts("A dozen female servants.");
            player->female_servants += 12;
            break;
        case 3:
            puts("A giant hamburger!");
            player->food += 50;
            break;
        case 4:
            puts("A bottle of poison.");
            ++player->poison;
            break;
        case 5:
            if (!player->talisman_of_braminar) {
                puts("The Talisman of Braminar!");
                player->talisman_of_braminar = true;
            } else {
                puts("A box of Duncin' Doughnuts!");
                player->food += 12;
            }
            break;
        }
    }
    return wait_for_key();
}

bool run_event(Player* player)
{
    switch (random_number(16) + 1) {
    case 1: return event_town(player, false);
    case 2: return event_town(player, true);
    case 3: return event_gypsy_camp(player);
    case 4: return event_combat(player);
    case 5: return event_thicket(player);
    case 6: return event_hollow_tree(player);
    case 7: return event_grass_hut(player);
    case 8:
        if (player->ring_power > 0) {
            return event_mountain_trail(player);
        } else {
            return event_combat(player);
        }
        break;
    case 9:
        if (player->illness_protection) {
            return event_combat(player);
        }
        return event_sick_servants(player);
    case 10: return event_storm(player);
    case 11: return event_dark_castle(player);
    case 12: return event_enchanted_forest(player);
    case 13: return event_empty_tree(player);
    case 14: return event_flowing_river(player);
    case 15: return event_statue_of_pan(player);
    case 16: return event_overlords_keep(player);
    }
    puts("This encounter is not implemented yet.");
    return wait_for_key();
}
