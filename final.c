#define _XOPEN_SOURCE 700

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

#include "braminar.h"

extern int random_number(int limit);
extern int read_key(void);
extern void print_player_stats(const Player* player);
extern bool wait_for_fresh_key(void);

extern int male_servant_price;
extern int female_servant_price;

static int final_roll(int limit)
{
    return limit > 0 ? random_number(limit) + 1 : 0;
}

FinalArmy convert_final_assets(const Player* player)
{
    double worth = player->gold;
    worth += player->male_servants * male_servant_price;
    worth += player->female_servants * female_servant_price;
    worth += player->medicine * 3;
    worth += player->poison * 100;
    worth += player->swords * final_roll(100);
    worth += player->bows * final_roll(100);
    worth += player->arrows * final_roll(20);
    worth += player->daggers * final_roll(100);
    if (player->horse) {
        worth += 100;
    }
    if (player->cart) {
        worth += 200;
    }
    if (player->level > 20) {
        worth += (player->level - 20) * 1000;
    }
    FinalArmy army;
    army.net_worth = worth;
    army.soldiers = (int)(worth / 7 + 0.5);
    army.enemy_soldiers = final_roll(army.soldiers) + army.soldiers / 2;
    return army;
}

static FinalArmy prepare_final_army(const Player* player)
{
    puts("\nNow attacking the Overlord's Keep!");
    puts("Now converting assets into an army.");
    const struct timespec conversion_delay = {1, 0};
    nanosleep(&conversion_delay, NULL);
    FinalArmy army = convert_final_assets(player);
    printf("Your net worth is %.0f gold pieces.\n", army.net_worth);
    printf("You have %d soldiers.\n", army.soldiers);
    printf("The Overlord has %d soldiers.\n", army.enemy_soldiers);
    if (!wait_for_fresh_key()) {
        exit(EXIT_SUCCESS);
    }

    return army;
}

static void final_delay(int milliseconds)
{
    struct timespec delay = {milliseconds / 1000, (milliseconds % 1000) * 1000000L};
    fflush(stdout);
    nanosleep(&delay, NULL);
}

typedef enum {
    BATTLE_NAME_CENTER,
    BATTLE_NAME_RIGHT
} BattleNameAlignment;

static void print_battle_name(int row, int col, const char* name, const char* suffix,
                              BattleNameAlignment alignment)
{
    const int suffix_width = (int)strlen(suffix);
    const int max_name_width = 25 - suffix_width;
    const char* end = name + strlen(name);
    if (alignment == BATTLE_NAME_RIGHT) {
        while (end > name && end[-1] == ' ') {
            --end;
        }
    }
    const char* cursor = name;
    const char* ellipsis_end = name;
    int width = 0;
    int ellipsis_width = 0;
    mbstate_t state = {0};
    locale_t locale = newlocale(LC_CTYPE_MASK, "", (locale_t)0);
    locale_t previous_locale = locale ? uselocale(locale) : (locale_t)0;

    while (cursor < end) {
        wchar_t character;
        size_t length = mbrtowc(&character, cursor, (size_t)(end - cursor), &state);
        if (length == (size_t)-1 || length == (size_t)-2) {
            break;
        }
        int columns = wcwidth(character);
        if (columns < 0 || width + columns > max_name_width) {
            break;
        }
        cursor += length;
        width += columns;
        if (width <= max_name_width - 3) {
            ellipsis_end = cursor;
            ellipsis_width = width;
        }
    }

    if (previous_locale) {
        uselocale(previous_locale);
    }
    if (locale) {
        freelocale(locale);
    }

    const char* ellipsis = "";
    if (cursor < end) {
        cursor = ellipsis_end;
        width = ellipsis_width + 3;
        ellipsis = "...";
    }
    width += suffix_width;
    int offset = alignment == BATTLE_NAME_RIGHT ? width - 1 : (width - 1) / 2;
    printf("\033[%d;%dH%.*s%s%s", row, col - offset, (int)(cursor - name), name, ellipsis, suffix);
}

static void final_army_event(FinalArmy* army)
{
    static const char* messages[] = {
        "Your soldiers are low on morale.",
        "Your soldiers are high on morale!",
        "You capture an enemy magic user!",
        "One of your magic users is captured.",
        "One of your assassins was successful!",
        "One of your captains was assassinated.",
        "Your surprise attack succeeds!",
        "The enemy surprised your troops.",
        "Your army utilized a magical weapon!",
        "The enemy uses a magical weapon against you."
    };
    int event = final_roll(10);
    /* Morale messages describe the player. The remaining events alternate sides. */
    bool overlord_event = event > 2 && event % 2 == 0;
    printf("\033[2;3H%s\033[3;3H%s", overlord_event ? "Overlord" : "Player", messages[event - 1]);
    int change;
    switch (event) {
    case 1: change = -final_roll(10); break;
    case 2: change = final_roll(10); break;
    case 3: change = final_roll(army->enemy_soldiers / 4); break;
    case 4: change = -final_roll(army->soldiers / 4); break;
    case 5: change = final_roll(army->enemy_soldiers / 2); break;
    case 6: change = -final_roll(army->soldiers / 2); break;
    case 7:
    case 9: change = final_roll(army->soldiers); break;
    default: change = -final_roll(army->enemy_soldiers); break;
    }
    if (change > 0) {
        army->enemy_soldiers -= change;
    } else {
        army->soldiers += change;
    }
    final_delay(3000);
    printf("\033[3;3H%54s\033[2;3H%54s", "", "");
}

static void final_army_counts(const FinalArmy* army)
{
    printf("\033[11;25H%d   \033[11;55H%d   ", army->soldiers, army->enemy_soldiers);
}

static void final_army_bar(int row, int current, int initial)
{
    int filled = (int)(75.0 * current / initial + 0.5);
    printf("\033[%d;1H", row);
    for (int i = 0; i < 75; ++i) {
        fputs(i < filled ? "▓" : "░", stdout);
    }
}

static void final_army_percentages(const FinalArmy* army, const FinalArmy* initial)
{
    final_army_bar(20, army->soldiers, initial->soldiers);
    final_army_bar(21, army->enemy_soldiers, initial->enemy_soldiers);
}

static void final_army_casualties(FinalArmy* army)
{
    for (int i = 0; i < 5 && army->soldiers > 0 && army->enemy_soldiers > 0; ++i) {
        int roll = final_roll(army->soldiers + army->enemy_soldiers);
        if (roll < army->soldiers) {
            --army->enemy_soldiers;
        } else {
            --army->soldiers;
        }
    }
}

static void final_army_round(FinalArmy* army, const FinalArmy* initial)
{
    final_army_counts(army);
    final_army_casualties(army);
    final_army_percentages(army, initial);
    if (army->soldiers > 0 && army->enemy_soldiers > 0 && final_roll(100) < 5) {
        final_army_event(army);
    }
    if (army->soldiers > 0 && army->enemy_soldiers > 0 && initial->soldiers < 10000) {
        final_delay(100 - initial->soldiers / 100);
    }
}

static bool fight_final_armies(const Player* player, FinalArmy* army)
{
    FinalArmy initial = *army;
    printf("\033[2J\033[H");
    print_battle_name(10, 26, player->name, "'s Army", BATTLE_NAME_CENTER);
    print_battle_name(10, 56, "Overlord", "'s Army", BATTLE_NAME_CENTER);
    printf("\033[19;1HPlayer's Percentage\033[22;1HOverlord's Percentage");
    do {
        final_army_round(army, &initial);
    } while (army->soldiers > 0 && army->enemy_soldiers > 0);
    if (army->soldiers < 0) {
        army->soldiers = 0;
    }
    if (army->enemy_soldiers < 0) {
        army->enemy_soldiers = 0;
    }
    final_army_counts(army);
    final_army_percentages(army, &initial);
    printf("\033[23;1H");
    return army->soldiers > 0;
}

typedef struct {
    double player_hp;
    double overlord_hp;
} FinalDuel;

enum {
    DUEL_FACE_ROW = 11,
    DUEL_PLAYER_FACE_COL = 33,
    DUEL_OVERLORD_FACE_COL = 35,
    DUEL_PLAYER_LABEL_COL = DUEL_PLAYER_FACE_COL - 2,
    DUEL_OVERLORD_LABEL_COL = DUEL_OVERLORD_FACE_COL + 2
};

static FinalDuel prepare_final_duel(const Player* player)
{
    FinalDuel duel;
    duel.player_hp = player->level * 10;
    duel.overlord_hp = final_roll((int)duel.player_hp) + duel.player_hp / 3;
    return duel;
}

static void final_duel_figure(int row, int col, const char* text)
{
    printf("\033[%d;%dH%s", row, col, text);
}

static void final_duel_animation(bool player, int kind)
{
    int home = player ? 33 : 35;
    const char* figure = player ? "☺" : "☻";
    if (kind == 1) {
        for (int i = 0; i < 3; ++i) {
            final_duel_figure(DUEL_FACE_ROW, player ? 33 : 34, player ? " ☺" : "☻ ");
            final_delay(100);
            final_delay(100);
            final_duel_figure(DUEL_FACE_ROW, player ? 33 : 34, player ? "☺ " : " ☻");
            final_delay(100);
        }
    } else if (kind == 2) {
        final_duel_figure(DUEL_FACE_ROW, home, " ");
        for (int i = 0; i < 4; ++i) {
            int target = player ? 35 : 33;
            final_duel_figure(DUEL_FACE_ROW - 2, target, figure);
            final_delay(100);
            final_duel_figure(DUEL_FACE_ROW - 2, target, " ");
            final_duel_figure(DUEL_FACE_ROW - 1, target, figure);
            final_delay(100);
            final_duel_figure(DUEL_FACE_ROW - 1, target, " ");
            final_delay(100);
        }
        final_duel_figure(DUEL_FACE_ROW, home, figure);
    } else {
        for (int i = 0; i < 5; ++i) {
            final_duel_figure(DUEL_FACE_ROW, 34, "-");
            final_delay(100);
            final_duel_figure(DUEL_FACE_ROW, 34, player ? "/" : "\\");
            final_delay(100);
        }
        final_duel_figure(DUEL_FACE_ROW, 34, " ");
    }
}

static void draw_final_duel(const Player* player)
{
    printf("\033[2J\033[H\033[12;9H--------------------------------------------------");
    for (int col = 9; col <= DUEL_PLAYER_FACE_COL; ++col) {
        final_duel_figure(DUEL_FACE_ROW, col, "☺");
        final_delay(10);
        final_duel_figure(DUEL_FACE_ROW, col, " ");
    }
    final_duel_figure(DUEL_FACE_ROW, DUEL_PLAYER_FACE_COL, "☺");
    print_battle_name(13, DUEL_PLAYER_LABEL_COL, player->name, "", BATTLE_NAME_RIGHT);
    for (int col = 59; col >= DUEL_OVERLORD_FACE_COL; --col) {
        final_duel_figure(DUEL_FACE_ROW, col, "☻");
        final_delay(10);
        final_duel_figure(DUEL_FACE_ROW, col, " ");
    }
    final_duel_figure(DUEL_FACE_ROW, DUEL_OVERLORD_FACE_COL, "☻");
    final_duel_figure(13, DUEL_OVERLORD_LABEL_COL, "Overlord");
    final_delay(1000);
}

static void final_duel_attack(FinalDuel* duel, bool player)
{
    static const char* player_messages[] = {
        "You miss him.", "You slightly nicked him.", "You smack him in the face.",
        "You slug him in the gut.", "You beat him with a tree branch.", "You stomp on him.",
        "You slice into him with a dagger.", "Your sword cuts deep into the Overlord."
    };
    static const char* overlord_messages[] = {
        "He misses you.", "He slightly nicks you.", "He hits you in the face.",
        "He kicks you in the shins.", "He tackles you.", "He stomps on you.",
        "He cuts your skin with a knife.", "He chops you up some."
    };
    static const double player_damage[] = {0, 0.3, 1.2, 2.4, 4.8, 7.5, 9.6, 12.7};
    static const double overlord_damage[] = {0, 0.3, 1.2, 2.2, 4.6, 6.8, 9.4, 11.2};
    const double damage_multiplier = 1.5;
    int attack = final_roll(8) - 1;
    final_duel_figure(player ? 2 : 4, 4,
                      player ? player_messages[attack] : overlord_messages[attack]);
    if (player) {
        duel->overlord_hp -= player_damage[attack] * damage_multiplier;
    } else {
        duel->player_hp -= overlord_damage[attack] * damage_multiplier;
    }
    if (attack >= 2) {
        final_duel_animation(player, attack / 2);
    }
}

static void final_duel_round(FinalDuel* duel)
{
    final_duel_attack(duel, true);
    if (duel->overlord_hp > 0) {
        final_duel_attack(duel, false);
    }
    const int hp_width = 16;
    printf("\033[14;%dH%*.2f\033[14;%dH%-*.2f\033[16;1H",
           DUEL_PLAYER_LABEL_COL - hp_width + 1, hp_width, duel->player_hp,
           DUEL_OVERLORD_LABEL_COL, hp_width, duel->overlord_hp);
    if (duel->player_hp > 0 && duel->overlord_hp > 0) {
        final_delay(1000);
        printf("\033[2;4H%50s\033[4;4H%50s", "", "");
    }
}

static bool fight_overlord(const Player* player)
{
    FinalDuel duel = prepare_final_duel(player);
    draw_final_duel(player);
    if (player->talisman_of_braminar) {
        final_duel_figure(DUEL_FACE_ROW - 1, 34, "Φ");
        duel.overlord_hp = 0;
    } else {
        do {
            final_duel_round(&duel);
        } while (duel.player_hp > 0 && duel.overlord_hp > 0);
    }
    bool won = duel.player_hp > 0;
    if (won) {
        final_duel_figure(DUEL_FACE_ROW, 35, "⌂ r.i.p.");
    } else {
        final_duel_figure(DUEL_FACE_ROW, 26, "r.i.p. ⌂");
    }
    printf("\033[19;4H");
    if (!won) {
        puts("The Overlord has slain you in hand-to-hand combat.");
    } else if (player->talisman_of_braminar) {
        puts("You use the Talisman to defeat the Overlord!");
    } else {
        puts("The Overlord falls to the ground, lifeless.");
    }
    printf("\033[20;4H");
    if (!wait_for_fresh_key()) {
        exit(EXIT_SUCCESS);
    }
    return won;
}

static void final_reward(const Player* player)
{
    static const char* rewards[] = {
        "\n   You are given a werewolf-killing sword!",
        "\n   You are given a shield of invincibility!",
        "\n   You are given a talisman of charming!",
        "\n   You are given a magic flying carpet!",
        "\n   You are given the Ring of Power!",
        "\n   You are given the Wand of Wonder!",
        "\n   You are given a flying vacuum cleaner!",
        "\n   You are given a castle and an army!"
    };
    int reward = final_roll(10);
    if (reward <= 2) {
        const char* spouse;
        if (player->gender == 'M') {
            spouse = reward == 1 ? "fair princess Vanna White" : "fair princess Heather Locklear";
        } else {
            spouse = reward == 1 ? "valiant prince Tom Cruise" : "valiant prince Robert Redford";
        }
        printf("\n   You are wed to the %s!\n", spouse);
    } else {
        puts(rewards[reward - 3]);
    }
}

static void finish_final_victory(const Player* player)
{
    printf("\033[2J\033[H");
    if (player->ring_power > 0) {
        puts("You have defeated the Overlord, but somewhere through your");
        puts("travels, you acquired the Ring of Doom.  Being the mightiest");
        puts("being on Braminar, the Ring takes over your mind, and ");
        puts("causes you to become cruel & unjust.  You are now the new Overlord!");
        puts("Ha ha ha ha ha!");
        return;
    }
    if (!player->good_looks) {
        puts("You now become the new King of Braminar.  Unfortunately,");
        puts("you were hit by an ugly stick at one time, and since");
        puts("you are so ugly, your people tend to avoid you!");
    }

    printf("\n                        %s\n\n", player->name);
    puts("   Has defeated the Overlord's forces, and beaten the Overlord");
    printf("   himself in combat.  %s is now the new King of\n", player->name);
    puts("   BRAMINAR!  The King finished with the following stats.\n");
    print_player_stats(player);
    final_reward(player);
    puts("   Congratulations!\n");
    puts("Any key.");
    read_key();
}

void start_final_battle(const Player* player)
{
    FinalArmy army = prepare_final_army(player);
    bool army_won = army.soldiers != 0 && fight_final_armies(player, &army);
    if (army_won) {
        puts("Your army has successfully vanquished the Overlord's forces!");
    } else{
        puts("Your army perished.  You are captured by the Overlord.");
    }
    if (!wait_for_fresh_key() || !army_won) {
        exit(EXIT_SUCCESS);
    }
    if (fight_overlord(player)) {
        finish_final_victory(player);
    }
    exit(EXIT_SUCCESS);
}
