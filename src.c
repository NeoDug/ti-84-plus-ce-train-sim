#include <tice.h>
#include <graphx.h>
#include <keypadc.h>
#include <stdio.h>
#include <math.h>
#include <fileioc.h>

#define APPVAR_NAME "TrainScv"

typedef struct {
    int high_score;
    int total_bank;
    int power_lvl;
    int brake_lvl;
    bool train_unlocked[3];
} SaveData;

typedef struct {
    const char *name;
    float distance;
    float limit_after;
    float gradient;
    bool is_junction;
    const char *branch_name;
    int passenger_type;
    float target_time;
} Station;

/* --- Persistent Save Data Management --- */
SaveData load_save_data(void) {
    ti_var_t slot;
    SaveData data = {1000, 0, 0, 0, {true, false, false}};
    slot = ti_Open(APPVAR_NAME, "r");
    if (slot) {
        if (ti_GetSize(slot) == sizeof(SaveData)) {
            ti_Read(&data, sizeof(SaveData), 1, slot);
        }
        ti_Close(slot);
    }
    if (data.power_lvl < 0 || data.power_lvl > 5) data.power_lvl = 0;
    if (data.brake_lvl < 0 || data.brake_lvl > 5) data.brake_lvl = 0;
    data.train_unlocked[0] = true;
    return data;
}

void write_save_data(SaveData data) {
    ti_var_t slot;
    if ((slot = ti_Open(APPVAR_NAME, "r"))) {
        ti_Close(slot);
        ti_Delete(APPVAR_NAME);
    }
    slot = ti_Open(APPVAR_NAME, "w");
    if (slot) {
        ti_Write(&data, sizeof(SaveData), 1, slot);
        ti_SetArchiveStatus(APPVAR_NAME, true);
        ti_Close(slot);
    }
}

int main(void) {
    SaveData save = load_save_data();
    int train_choice = 0;
    int level_choice = 1;
    int weather_choice = 0;
    int contract_choice = 0; /* 0: Standard, 1: VIP Rush, 2: Heavy Freight */
    bool in_shop = false;
    int shop_cursor = 0;
    bool confirm_reset = false;
    const char *menu_msg = "[2ND] DEPART   |   [MODE] SHOP";
    const char *shop_msg = "SELECT ITEM & PRESS [2ND]";

    const char *train_names[3] = {"Commuter EMU", "Freight Heavy", "High-Speed Express"};
    int train_unlock_cost[3]   = {0, 600, 1200};
    float train_power[3]       = {0.55f, 0.30f, 0.70f};
    float train_brake_pow[3]   = {0.80f, 1.10f, 0.65f};
    float train_mass[3]        = {1.0f,  2.2f,  0.8f};

    const char *level_names[3] = {"Short Branch", "Mainline Express", "Alpine Mountain"};
    const char *weather_names[2] = {"Clear (Dry Rails)", "Rain (Slippery Rails)"};
    const char *contract_names[3] = {"Standard Commuter ($200)", "VIP Express Bounty ($400)", "Heavy Freight Haul ($600)"};
    const char *pax_short[3] = {"COMM", "TOUR", "VIP "};

    gfx_Begin();
    gfx_SetDrawBuffer();

    /* --- SETUP MENU & UPGRADE / UNLOCK WORKSHOP --- */
    while (true) {
        kb_Scan();
        static uint8_t p_up = 0, p_down = 0, p_left = 0, p_right = 0, p_alpha = 0, p_mode = 0, p_2nd = 0, p_clear = 0, p_sub = 0;
        uint8_t up = kb_Data[7] & kb_Up;
        uint8_t down = kb_Data[7] & kb_Down;
        uint8_t left = kb_Data[7] & kb_Left;
        uint8_t right = kb_Data[7] & kb_Right;
        uint8_t alpha = kb_Data[2] & kb_Alpha;
        uint8_t mode = kb_Data[1] & kb_Mode;
        uint8_t k2nd = kb_Data[1] & kb_2nd;
        uint8_t kclear = kb_Data[6] & kb_Clear;
        uint8_t sub = kb_Data[6] & kb_Sub;

        if (in_shop) {
            if ((kclear && !p_clear) || (mode && !p_mode)) {
                in_shop = false;
                confirm_reset = false;
                menu_msg = save.train_unlocked[train_choice] ? "[2ND] DEPART   |   [MODE] SHOP" : "LOCKED! PRESS [2ND] TO UNLOCK";
            }
            if (up && !p_up && shop_cursor > 0) {
                shop_cursor--;
                confirm_reset = false;
            }
            if (down && !p_down && shop_cursor < 4) {
                shop_cursor++;
                confirm_reset = false;
            }

            int pwr_cost = (save.power_lvl + 1) * 250;
            int brk_cost = (save.brake_lvl + 1) * 250;

            if (k2nd && !p_2nd) {
                if (shop_cursor == 0) {
                    if (save.power_lvl >= 5) {
                        shop_msg = "POWER ALREADY AT MAX LEVEL!";
                    } else if (save.total_bank >= pwr_cost) {
                        save.total_bank -= pwr_cost;
                        save.power_lvl++;
                        write_save_data(save);
                        shop_msg = "TRACTION MOTORS UPGRADED!";
                    } else {
                        shop_msg = "INSUFFICIENT FUNDS IN BANK!";
                    }
                } else if (shop_cursor == 1) {
                    if (save.brake_lvl >= 5) {
                        shop_msg = "BRAKES ALREADY AT MAX LEVEL!";
                    } else if (save.total_bank >= brk_cost) {
                        save.total_bank -= brk_cost;
                        save.brake_lvl++;
                        write_save_data(save);
                        shop_msg = "DISC BRAKES UPGRADED!";
                    } else {
                        shop_msg = "INSUFFICIENT FUNDS IN BANK!";
                    }
                } else if (shop_cursor == 2) {
                    if (save.train_unlocked[1]) {
                        shop_msg = "FREIGHT HEAVY ALREADY UNLOCKED!";
                    } else if (save.total_bank >= train_unlock_cost[1]) {
                        save.total_bank -= train_unlock_cost[1];
                        save.train_unlocked[1] = true;
                        write_save_data(save);
                        shop_msg = "UNLOCKED: FREIGHT HEAVY!";
                    } else {
                        shop_msg = "NEED $600 FOR FREIGHT HEAVY!";
                    }
                } else if (shop_cursor == 3) {
                    if (save.train_unlocked[2]) {
                        shop_msg = "HIGH-SPEED ALREADY UNLOCKED!";
                    } else if (save.total_bank >= train_unlock_cost[2]) {
                        save.total_bank -= train_unlock_cost[2];
                        save.train_unlocked[2] = true;
                        write_save_data(save);
                        shop_msg = "UNLOCKED: HIGH-SPEED EXPRESS!";
                    } else {
                        shop_msg = "NEED $1200 FOR HIGH-SPEED!";
                    }
                } else if (shop_cursor == 4) {
                    if (!confirm_reset) {
                        confirm_reset = true;
                        shop_msg = "PRESS [2ND] AGAIN TO WIPE DATA!";
                    } else {
                        save = (SaveData){1000, 0, 0, 0, {true, false, false}};
                        write_save_data(save);
                        train_choice = 0;
                        confirm_reset = false;
                        shop_msg = "CAREER SAVE DATA RESET!";
                    }
                }
            }

            gfx_FillScreen(16);
            gfx_SetColor(24);
            gfx_FillRectangle(12, 8, 296, 224);
            gfx_SetColor(231);
            gfx_Rectangle(12, 8, 296, 224);

            gfx_SetTextScale(2, 2);
            gfx_SetTextFGColor(231);
            gfx_PrintStringXY("WORKSHOP & DEPOT", 36, 12);

            gfx_SetTextScale(1, 1);
            char sb_buf[54];
            sprintf(sb_buf, "AVAILABLE CAREER BANK: $%d", save.total_bank);
            gfx_SetTextFGColor(192);
            gfx_PrintStringXY(sb_buf, 54, 30);

            for (int row = 0; row < 5; row++) {
                int ry = 42 + (row * 28);
                uint8_t row_bg = 16;
                if (shop_cursor == row) {
                    row_bg = (row == 4 && confirm_reset) ? 160 : 224;
                }
                gfx_SetColor(row_bg);
                gfx_FillRectangle(20, ry, 280, 25);
                gfx_SetColor(shop_cursor == row ? 255 : 74);
                gfx_Rectangle(20, ry, 280, 25);

                gfx_SetTextFGColor(255);
                if (row == 0) {
                    sprintf(sb_buf, "1. MOTOR POWER [LV %d/5] (+%.2f ACC)", save.power_lvl, save.power_lvl * 0.05f);
                    gfx_PrintStringXY(sb_buf, 26, ry + 3);
                    gfx_SetTextFGColor(save.power_lvl >= 5 ? 192 : 231);
                    if (save.power_lvl >= 5) sprintf(sb_buf, "   STATUS: MAXED OUT");
                    else sprintf(sb_buf, "   COST: $%d", pwr_cost);
                    gfx_PrintStringXY(sb_buf, 26, ry + 14);
                } else if (row == 1) {
                    sprintf(sb_buf, "2. DISC BRAKES [LV %d/5] (+%.2f BRK)", save.brake_lvl, save.brake_lvl * 0.08f);
                    gfx_PrintStringXY(sb_buf, 26, ry + 3);
                    gfx_SetTextFGColor(save.brake_lvl >= 5 ? 192 : 231);
                    if (save.brake_lvl >= 5) sprintf(sb_buf, "   STATUS: MAXED OUT");
                    else sprintf(sb_buf, "   COST: $%d", brk_cost);
                    gfx_PrintStringXY(sb_buf, 26, ry + 14);
                } else if (row == 2) {
                    gfx_PrintStringXY("3. LOCOMOTIVE: FREIGHT HEAVY", 26, ry + 3);
                    gfx_SetTextFGColor(save.train_unlocked[1] ? 192 : 231);
                    if (save.train_unlocked[1]) sprintf(sb_buf, "   STATUS: UNLOCKED & READY");
                    else sprintf(sb_buf, "   UNLOCK COST: $%d", train_unlock_cost[1]);
                    gfx_PrintStringXY(sb_buf, 26, ry + 14);
                } else if (row == 3) {
                    gfx_PrintStringXY("4. LOCOMOTIVE: HIGH-SPEED EXPRESS", 26, ry + 3);
                    gfx_SetTextFGColor(save.train_unlocked[2] ? 192 : 231);
                    if (save.train_unlocked[2]) sprintf(sb_buf, "   STATUS: UNLOCKED & READY");
                    else sprintf(sb_buf, "   UNLOCK COST: $%d", train_unlock_cost[2]);
                    gfx_PrintStringXY(sb_buf, 26, ry + 14);
                } else {
                    gfx_SetTextFGColor(confirm_reset ? 231 : 224);
                    gfx_PrintStringXY("5. RESET CAREER SAVE DATA", 26, ry + 3);
                    gfx_SetTextFGColor(255);
                    if (confirm_reset) {
                        gfx_PrintStringXY("   WARNING: PRESS [2ND] TO CONFIRM!", 26, ry + 14);
                    } else {
                        gfx_PrintStringXY("   WIPE BANK, UPGRADES & UNLOCKS", 26, ry + 14);
                    }
                }
            }

            gfx_SetTextFGColor(confirm_reset ? 224 : 231);
            gfx_PrintStringXY(shop_msg, 30, 188);
            gfx_SetTextFGColor(222);
            gfx_PrintStringXY("[2ND] SELECT / BUY  |  [MODE] BACK", 34, 210);

        } else {
            if (kclear && !p_clear) { gfx_End(); return 0; }
            if (mode && !p_mode) {
                in_shop = true;
                confirm_reset = false;
                shop_msg = "SELECT ITEM & PRESS [2ND]";
            }

            if (up && !p_up && train_choice > 0) {
                train_choice--;
                menu_msg = save.train_unlocked[train_choice] ? "[2ND] DEPART   |   [MODE] SHOP" : "LOCKED! PRESS [2ND] TO UNLOCK";
            }
            if (down && !p_down && train_choice < 2) {
                train_choice++;
                menu_msg = save.train_unlocked[train_choice] ? "[2ND] DEPART   |   [MODE] SHOP" : "LOCKED! PRESS [2ND] TO UNLOCK";
            }
            if (right && !p_right && level_choice < 2) level_choice++;
            if (left && !p_left && level_choice > 0) level_choice--;
            if (alpha && !p_alpha) weather_choice = 1 - weather_choice;
            if (sub && !p_sub) contract_choice = (contract_choice + 1) % 3;

            if (k2nd && !p_2nd) {
                if (save.train_unlocked[train_choice]) {
                    break;
                } else {
                    int cost = train_unlock_cost[train_choice];
                    if (save.total_bank >= cost) {
                        save.total_bank -= cost;
                        save.train_unlocked[train_choice] = true;
                        write_save_data(save);
                        menu_msg = "TRAIN UNLOCKED! [2ND] TO DEPART";
                    } else {
                        menu_msg = "NOT ENOUGH CASH IN CAREER BANK!";
                    }
                }
            }

            gfx_FillScreen(16);
            gfx_SetColor(24);
            gfx_FillRectangle(12, 8, 296, 224);
            gfx_SetColor(222);
            gfx_Rectangle(12, 8, 296, 224);

            gfx_SetTextScale(2, 2);
            gfx_SetTextFGColor(231);
            gfx_PrintStringXY("TRAIN SIMULATOR", 44, 12);
            
            gfx_SetTextScale(1, 1);
            char bank_buf[54];
            sprintf(bank_buf, "BANK: $%d | PWR LV:%d | BRK LV:%d", save.total_bank, save.power_lvl, save.brake_lvl);
            gfx_SetTextFGColor(192);
            gfx_PrintStringXY(bank_buf, 26, 30);

            gfx_SetTextFGColor(200);
            gfx_PrintStringXY("1. LOCOMOTIVE (UP/DOWN):", 24, 44);
            for (int i = 0; i < 3; i++) {
                bool unlocked = save.train_unlocked[i];
                if (i == train_choice) {
                    gfx_SetColor(unlocked ? 224 : 72);
                    gfx_FillRectangle(24, 55 + (i * 13), 272, 11);
                    gfx_SetTextFGColor(unlocked ? 255 : 231);
                } else {
                    gfx_SetTextFGColor(unlocked ? 222 : 148);
                }

                char t_label[48];
                if (unlocked) sprintf(t_label, "%s", train_names[i]);
                else sprintf(t_label, "%s [LOCKED - $%d]", train_names[i], train_unlock_cost[i]);
                gfx_PrintStringXY(t_label, 30, 56 + (i * 13));
            }

            gfx_SetTextFGColor(200);
            gfx_PrintStringXY("2. ROUTE (LEFT/RIGHT):", 24, 98);
            for (int i = 0; i < 3; i++) {
                if (i == level_choice) {
                    gfx_SetColor(25);
                    gfx_FillRectangle(24, 110 + (i * 13), 272, 11);
                    gfx_SetTextFGColor(255);
                } else {
                    gfx_SetTextFGColor(222);
                }
                gfx_PrintStringXY(level_names[i], 30, 111 + (i * 13));
            }

            gfx_SetTextFGColor(200);
            gfx_PrintStringXY("3. CONTRACT [-] & WEATHER [ALPHA]:", 24, 153);
            gfx_SetColor(31);
            gfx_FillRectangle(24, 165, 272, 13);
            gfx_SetTextFGColor(255);
            char c_buf[54];
            sprintf(c_buf, "   CONTRACT: %s", contract_names[contract_choice]);
            gfx_PrintStringXY(c_buf, 28, 167);

            gfx_SetColor(weather_choice == 1 ? 27 : 28);
            gfx_FillRectangle(24, 181, 272, 13);
            gfx_SetTextFGColor(255);
            sprintf(c_buf, "   WEATHER:  %s", weather_names[weather_choice]);
            gfx_PrintStringXY(c_buf, 28, 183);

            gfx_SetTextFGColor(save.train_unlocked[train_choice] ? 231 : 224);
            gfx_PrintStringXY(menu_msg, 34, 210);
        }

        p_up = up; p_down = down; p_left = left; p_right = right; p_alpha = alpha; p_mode = mode; p_2nd = k2nd; p_clear = kclear; p_sub = sub;
        gfx_SwapDraw();
        delay(80);
    }

    /* --- ROUTE & PASSENGER INITIALIZATION --- */
    Station route[6];
    int num_stations = 4;
    float max_route_dist = 5500.0f;

    if (level_choice == 0) {
        num_stations = 3;
        max_route_dist = 3500.0f;
        route[0] = (Station){"VALLEY", 0.0f, 70.0f, 0.0f, false, "", 0, 0.0f};
        route[1] = (Station){"BROOK", 1500.0f, 60.0f, 0.5f, true, "SCENIC LOOP", 1, 45.0f};
        route[2] = (Station){"MEADOW", 3500.0f, 0.0f, 0.0f, false, "", 0, 95.0f};
    } else if (level_choice == 1) {
        num_stations = 4;
        max_route_dist = 5500.0f;
        route[0] = (Station){"CENTRAL", 0.0f, 60.0f, 0.0f, false, "", 0, 0.0f};
        route[1] = (Station){"OAKWOOD", 1400.0f, 90.0f, 1.5f, true, "BYPASS", 1, 40.0f};
        route[2] = (Station){"RIVERSIDE", 3200.0f, 50.0f, -2.0f, false, "", 2, 85.0f};
        route[3] = (Station){"TERMINUS", 5500.0f, 0.0f, 0.0f, false, "", 0, 130.0f};
    } else {
        num_stations = 5;
        max_route_dist = 7500.0f;
        route[0] = (Station){"BASE", 0.0f, 50.0f, 0.0f, false, "", 0, 0.0f};
        route[1] = (Station){"RIDGE", 1800.0f, 40.0f, 3.5f, true, "TUNNEL", 2, 50.0f};
        route[2] = (Station){"SUMMIT", 3800.0f, 60.0f, 0.0f, false, "", 1, 100.0f};
        route[3] = (Station){"GORGE", 5600.0f, 45.0f, -3.0f, false, "", 2, 145.0f};
        route[4] = (Station){"PEAK", 7500.0f, 0.0f, 0.0f, false, "", 0, 190.0f};
    }

    float pos = 0.0f;
    float speed = 0.0f;
    int throttle = 0;
    int brake = 2;
    int next_stn = 1;
    int score = 1000;
    int ticket_revenue = (contract_choice == 2) ? 600 : (contract_choice == 1 ? 400 : 200);
    int safety_infractions = 0;
    int jerk_count = 0;
    float total_time_error = 0.0f;

    /* Mechanical Systems & Passenger Satisfaction */
    float sand_amount = 100.0f;
    bool sand_active = false;
    bool wheel_slip = false;
    float brake_air = 100.0f;
    float passenger_satisfaction = 100.0f;

    bool wipers_on = false;
    float wiper_phase = 0.0f;
    float rain_blur = 0.0f;
    float ai_train_dist = 950.0f;
    bool prev_in_tunnel = false;
    bool prev_on_bridge = false;

    float hazard_pos = 2100.0f;
    bool hazard_active = true;
    float whistle_pos = 1250.0f;
    bool whistle_active = true;
    bool horn_sounded = false;

    float alerter_timer = 0.0f;
    bool alerter_active = false;

    float elapsed = 0.0f;
    float dt = 0.05f;
    float tie_offset = 0.0f;
    float scenery_offset = 0.0f;
    int penalty_timer = 0;
    int atp_timer = 0;
    bool atp_tripped = false;
    int time_of_day = 0;
    float tod_timer = 0.0f;
    const char *status_msg = "[VARS] PAUSE | [TAN] HORN | [GRAPH] WIPER";

    bool at_station = false;
    bool doors_open = false;
    float dwell_timer = 0.0f;
    bool junction_selected = false;

    float pwr = train_power[train_choice] + (save.power_lvl * 0.05f);
    float brk = train_brake_pow[train_choice] + (save.brake_lvl * 0.08f);
    float mass = train_mass[train_choice] * (contract_choice == 2 ? 1.35f : 1.0f);
    float base_adhesion = (weather_choice == 1) ? 0.65f : 1.0f;

    while (true) {
        kb_Scan();
        if (kb_Data[6] & kb_Clear) break;

        static uint8_t prev_up = 0, prev_down = 0, prev_left = 0, prev_right = 0, prev_alpha = 0, prev_mode = 0, prev_del = 0, prev_pause = 0, prev_graph = 0, prev_tan = 0, prev_enter = 0;
        uint8_t up = kb_Data[7] & kb_Up;
        uint8_t down = kb_Data[7] & kb_Down;
        uint8_t left = kb_Data[7] & kb_Left;
        uint8_t right = kb_Data[7] & kb_Right;
        uint8_t alpha = kb_Data[2] & kb_Alpha;
        uint8_t mode = kb_Data[1] & kb_Mode;
        uint8_t del = kb_Data[1] & kb_Del;
        uint8_t graph = kb_Data[1] & kb_Graph;
        uint8_t tan = kb_Data[3] & kb_Tan;
        uint8_t enter = kb_Data[6] & kb_Enter;
        uint8_t pause_btn = (kb_Data[2] & kb_Vars) || (kb_Data[4] & kb_Stat);

        if (enter && !prev_enter) {
            if (alerter_active) {
                alerter_active = false;
                alerter_timer = 0.0f;
                status_msg = "ALERTER ACKNOWLEDGED";
            }
        }

        /* --- PAUSE MENU & TIMETABLE OVERLAY --- */
        if (pause_btn && !prev_pause) {
            bool abort_run = false;
            delay(150);
            while (true) {
                kb_Scan();
                if (kb_Data[6] & kb_Clear) {
                    abort_run = true;
                    break;
                }
                if ((kb_Data[2] & kb_Vars) || (kb_Data[4] & kb_Stat) || (kb_Data[1] & kb_2nd)) {
                    break;
                }

                gfx_FillScreen(16);
                gfx_SetColor(24);
                gfx_FillRectangle(10, 8, 300, 224);
                gfx_SetColor(231);
                gfx_Rectangle(10, 8, 300, 224);

                gfx_SetTextScale(2, 2);
                gfx_SetTextFGColor(231);
                gfx_PrintStringXY("SIMULATION PAUSED", 24, 14);

                gfx_SetTextScale(1, 1);
                char p_buf[54];
                int el_m = (int)(elapsed / 60.0f);
                int el_s = (int)(fmodf(elapsed, 60.0f));
                sprintf(p_buf, "CLOCK: %d:%02d  |  SCORE: %d  |  REV: $%d", el_m, el_s, score, ticket_revenue);
                gfx_SetTextFGColor(192);
                gfx_PrintStringXY(p_buf, 18, 35);

                gfx_SetColor(16);
                gfx_FillRectangle(18, 48, 284, 96);
                gfx_SetColor(74);
                gfx_Rectangle(18, 48, 284, 96);

                gfx_SetTextFGColor(200);
                gfx_PrintStringXY("STATION      DIST    TARGET  PAX   STATUS", 24, 52);
                gfx_SetColor(74);
                gfx_HorizLine(22, 62, 276);

                for (int i = 0; i < num_stations; i++) {
                    int sy = 66 + (i * 15);
                    int tm = (int)(route[i].target_time / 60.0f);
                    int ts = (int)(fmodf(route[i].target_time, 60.0f));
                    const char *st_label = "---";

                    if (i < next_stn) {
                        gfx_SetTextFGColor(148);
                        st_label = "DONE";
                    } else if (i == next_stn) {
                        gfx_SetTextFGColor(231);
                        st_label = "NEXT";
                    } else {
                        gfx_SetTextFGColor(255);
                    }

                    sprintf(p_buf, "%-10s  %4.0fM    %d:%02d   %s  %s",
                            route[i].name, route[i].distance, tm, ts, pax_short[route[i].passenger_type], st_label);
                    gfx_PrintStringXY(p_buf, 24, sy);
                }

                gfx_SetColor(16);
                gfx_FillRectangle(18, 150, 284, 56);
                gfx_SetColor(74);
                gfx_Rectangle(18, 150, 284, 56);

                gfx_SetTextFGColor(255);
                sprintf(p_buf, "PAS SATISFACTION: %3.0f%%   |   JERKS: %d", passenger_satisfaction, jerk_count);
                gfx_PrintStringXY(p_buf, 24, 155);

                gfx_SetTextFGColor(200);
                gfx_PrintStringXY("[UP/DN] THROTTLE  [LT/RT] BRAKE  [TAN] HORN", 24, 169);
                gfx_PrintStringXY("[ALPHA] DOORS     [DEL] SAND     [GRAPH] WIPER", 24, 181);
                gfx_PrintStringXY("[ENTER] ALERTER   JUNCTION: [<] MAIN [>] BRNCH", 24, 193);

                gfx_SetTextFGColor(231);
                gfx_PrintStringXY("[VARS/2ND] RESUME   |   [CLEAR] QUIT RUN", 26, 214);

                gfx_SwapDraw();
                delay(60);
            }
            if (abort_run) break;
            prev_pause = 1;
            delay(150);
            continue;
        }
        prev_pause = pause_btn;

        float dist_to_whistle = whistle_pos - pos;
        if (tan && !prev_tan) {
            if (dist_to_whistle > -15.0f && dist_to_whistle < 95.0f && !horn_sounded) {
                horn_sounded = true;
                score += 50;
                passenger_satisfaction += 5.0f;
                if (passenger_satisfaction > 100.0f) passenger_satisfaction = 100.0f;
                status_msg = "GRADE CROSSING HORN BLOWN (+50 PTS)";
            } else {
                status_msg = "HORN SOUNDED";
            }
        }

        if (graph && !prev_graph) {
            wipers_on = !wipers_on;
            status_msg = wipers_on ? "WINDSHIELD WIPERS: ON" : "WINDSHIELD WIPERS: OFF";
        }
        if (wipers_on) {
            wiper_phase += 5.5f * dt;
            rain_blur -= 45.0f * dt;
            if (rain_blur < 0.0f) rain_blur = 0.0f;
        } else if (weather_choice == 1) {
            rain_blur += 12.0f * dt;
            if (rain_blur > 100.0f) rain_blur = 100.0f;
        } else {
            rain_blur = 0.0f;
        }

        if (del && !prev_del) {
            if (sand_amount > 0.0f) {
                sand_active = !sand_active;
                status_msg = sand_active ? "TRACK SANDING ON (+TRACTION)" : "TRACK SANDING OFF";
            } else {
                sand_active = false;
                status_msg = "SAND HOPPER EMPTY!";
            }
        }
        if (sand_active) {
            sand_amount -= 6.5f * dt;
            if (sand_amount <= 0.0f) {
                sand_amount = 0.0f;
                sand_active = false;
                status_msg = "SAND HOPPER DEPLETED!";
            }
        }

        tod_timer += dt;
        if (tod_timer >= 45.0f) {
            tod_timer = 0.0f;
            time_of_day = (time_of_day + 1) % 3;
            status_msg = (time_of_day == 2) ? "NIGHTFALL - HEADLIGHT ON" : ((time_of_day == 1) ? "DUSK APPROACHING" : "DAYLIGHT");
        }
        if (mode && !prev_mode) {
            tod_timer = 0.0f;
            time_of_day = (time_of_day + 1) % 3;
            status_msg = (time_of_day == 2) ? "MODE: NIGHT (HEADLIGHT ON)" : ((time_of_day == 1) ? "MODE: DUSK" : "MODE: DAY");
        }

        if (throttle > 0 || brake > 0 || sand_active || tan || graph) {
            alerter_timer = 0.0f;
        } else if (!doors_open) {
            alerter_timer += dt;
            if (alerter_timer >= 28.0f && !alerter_active) {
                alerter_active = true;
            }
            if (alerter_timer >= 32.0f && alerter_active) {
                alerter_active = false;
                alerter_timer = 0.0f;
                atp_tripped = true;
                score -= 100;
                safety_infractions++;
                passenger_satisfaction -= 15.0f;
                status_msg = "ALERTER TRIP! EMERGENCY BRAKES";
            }
        }

        if (atp_tripped) {
            throttle = 0;
            brake = 3;
            if (speed <= 0.1f) {
                atp_tripped = false;
                status_msg = "ATP / ALERTER RESET. CLEAR";
            }
        } else {
            if (up && !prev_up && throttle < 4 && !doors_open) {
                if (brake >= 2 && speed > 2.0f) {
                    jerk_count++;
                    passenger_satisfaction -= 6.0f;
                }
                throttle++;
                brake = 0;
            }
            if (down && !prev_down && throttle > 0) throttle--;
        }
        
        float dist_to_stn = route[next_stn].distance - pos;
        if (route[next_stn].is_junction && dist_to_stn < 350.0f && dist_to_stn > 50.0f && !junction_selected) {
            if (left) {
                junction_selected = true;
                score += 100;
                status_msg = "SWITCH: STAYED ON MAINLINE";
            }
            if (right) {
                junction_selected = true;
                score += 200;
                max_route_dist += 500.0f;
                status_msg = "SWITCH: TAKING BRANCH LINE!";
            }
        }

        if (right && !prev_right && brake < 3 && (!route[next_stn].is_junction || dist_to_stn >= 350.0f)) {
            if (throttle >= 3 && speed > 2.0f) {
                jerk_count++;
                passenger_satisfaction -= 8.0f;
            }
            brake++;
            throttle = 0;
        }
        if (left && !prev_left && brake > 0 && (!route[next_stn].is_junction || dist_to_stn >= 350.0f)) brake--;
        if (kb_Data[1] & kb_2nd) {
            if (speed > 3.0f) {
                jerk_count++;
                passenger_satisfaction -= 20.0f;
            }
            throttle = 0;
            brake = 3;
            brake_air -= 4.0f * dt;
            if (brake_air < 15.0f) brake_air = 15.0f;
            status_msg = "EMERGENCY BRAKE APPLIED!";
        }

        if (alpha && !prev_alpha) {
            if (at_station) {
                if (!doors_open && dwell_timer <= 0.0f) {
                    doors_open = true;
                    dwell_timer = 5.0f;
                    status_msg = "DOORS OPEN - BOARDING PAX";
                } else if (doors_open && dwell_timer <= 0.0f) {
                    doors_open = false;
                    at_station = false;

                    float time_diff = fabsf(elapsed - route[next_stn].target_time);
                    total_time_error += time_diff;

                    int punctuality_bonus = 500;
                    if (time_diff > 15.0f) punctuality_bonus = 200;
                    else if (time_diff > 8.0f) punctuality_bonus = 350;

                    int pax_multiplier = (route[next_stn].passenger_type == 2) ? 3 : (route[next_stn].passenger_type == 1 ? 2 : 1);
                    score += punctuality_bonus * pax_multiplier;
                    
                    int station_tip = (int)((passenger_satisfaction / 100.0f) * 120.0f * pax_multiplier);
                    ticket_revenue += (45 * pax_multiplier * (level_choice + 1)) + station_tip;

                    status_msg = "DOORS CLOSED - CLEAR TO DEPART!";
                    next_stn++;
                    if (next_stn >= num_stations) {
                        if (weather_choice == 1) score += 200;
                        if (contract_choice == 1) score += 300;
                        if (contract_choice == 2) score += 500;

                        bool new_record = false;
                        if (score > save.high_score) {
                            save.high_score = score;
                            new_record = true;
                        }
                        save.total_bank += ticket_revenue;
                        write_save_data(save);

                        int rating_pts = 100;
                        rating_pts -= (safety_infractions * 15);
                        rating_pts -= (jerk_count * 4);
                        rating_pts -= (int)(total_time_error * 0.8f);
                        if (passenger_satisfaction > 85.0f) rating_pts += 15;

                        char grade_char = 'D';
                        uint8_t grade_col = 224;
                        const char *grade_title = "PROBATIONARY DRIVER";
                        if (rating_pts >= 92 && safety_infractions == 0) {
                            grade_char = 'S';
                            grade_col = 231;
                            grade_title = "MASTER EXPRESS ENGINEER";
                        } else if (rating_pts >= 80) {
                            grade_char = 'A';
                            grade_col = 192;
                            grade_title = "SENIOR LINE OPERATOR";
                        } else if (rating_pts >= 65) {
                            grade_char = 'B';
                            grade_col = 31;
                            grade_title = "CERTIFIED CONDUCTOR";
                        } else if (rating_pts >= 50) {
                            grade_char = 'C';
                            grade_col = 255;
                            grade_title = "STANDARD ENGINEER";
                        }

                        gfx_FillScreen(16);
                        gfx_SetColor(24);
                        gfx_FillRectangle(14, 10, 292, 220);
                        gfx_SetColor(222);
                        gfx_Rectangle(14, 10, 292, 220);

                        gfx_SetTextScale(2, 2);
                        gfx_SetTextFGColor(231);
                        gfx_PrintStringXY("ENGINEER REPORT", 42, 18);

                        gfx_SetColor(16);
                        gfx_FillRectangle(236, 44, 56, 56);
                        gfx_SetColor(grade_col);
                        gfx_Rectangle(236, 44, 56, 56);
                        gfx_SetTextScale(1, 1);
                        gfx_SetTextFGColor(200);
                        gfx_PrintStringXY("RANK", 250, 48);
                        gfx_SetTextScale(3, 3);
                        gfx_SetTextFGColor(grade_col);
                        char g_str[4];
                        sprintf(g_str, "%c", grade_char);
                        gfx_PrintStringXY(g_str, 255, 64);

                        gfx_SetTextScale(1, 1);
                        char r_buf[48];
                        gfx_SetTextFGColor(grade_col);
                        gfx_PrintStringXY(grade_title, 24, 44);

                        gfx_SetTextFGColor(255);
                        sprintf(r_buf, "RUN SCORE:   %d %s", score, new_record ? "(NEW!)" : "");
                        gfx_PrintStringXY(r_buf, 24, 62);

                        sprintf(r_buf, "TIME OFFSET: %.1f SEC", total_time_error);
                        gfx_PrintStringXY(r_buf, 24, 76);

                        gfx_SetTextFGColor(passenger_satisfaction >= 75.0f ? 192 : 224);
                        sprintf(r_buf, "PASSENGER SAT: %3.0f%%", passenger_satisfaction);
                        gfx_PrintStringXY(r_buf, 24, 90);

                        gfx_SetTextFGColor(jerk_count <= 2 ? 192 : 231);
                        sprintf(r_buf, "RIDE JERKS:  %d", jerk_count);
                        gfx_PrintStringXY(r_buf, 24, 104);

                        gfx_SetColor(16);
                        gfx_FillRectangle(24, 122, 272, 64);
                        gfx_SetColor(74);
                        gfx_Rectangle(24, 122, 272, 64);

                        gfx_SetTextFGColor(200);
                        gfx_PrintStringXY("CAREER EARNINGS & RECORDS", 32, 128);
                        gfx_SetTextFGColor(192);
                        sprintf(r_buf, "FARES & TIPS EARNED: +$%d", ticket_revenue);
                        gfx_PrintStringXY(r_buf, 32, 144);
                        gfx_SetTextFGColor(231);
                        sprintf(r_buf, "TOTAL CAREER BANK:  $%d", save.total_bank);
                        gfx_PrintStringXY(r_buf, 32, 158);
                        gfx_SetTextFGColor(255);
                        sprintf(r_buf, "ALL-TIME HIGH SCORE: %d", save.high_score);
                        gfx_PrintStringXY(r_buf, 32, 172);

                        gfx_SetTextFGColor(222);
                        gfx_PrintStringXY("PRESS [CLEAR] TO RETURN", 78, 202);
                        gfx_SwapDraw();
                        while (!(kb_Data[6] & kb_Clear)) kb_Scan();
                        break;
                    }
                }
            } else {
                status_msg = "CANNOT OPEN DOORS IN MOTION!";
            }
        }

        prev_up = up; prev_down = down; prev_left = left; prev_right = right; prev_alpha = alpha; prev_mode = mode; prev_del = del; prev_graph = graph; prev_tan = tan; prev_enter = enter;

        if (doors_open && dwell_timer > 0.0f) {
            dwell_timer -= dt;
            if (dwell_timer <= 0.0f) {
                dwell_timer = 0.0f;
                status_msg = "BOARDING DONE! PRESS [ALPHA]";
            }
        }

        float current_gradient = route[next_stn - 1].gradient;
        float speed_kmh = speed * 3.6f;
        dist_to_stn = route[next_stn].distance - pos;

        if (hazard_active && fabsf(pos - hazard_pos) < 12.0f) {
            if (speed_kmh > 4.0f) {
                score -= 400;
                safety_infractions++;
                passenger_satisfaction = 10.0f;
                speed = 0.0f;
                brake = 3;
                status_msg = "HAZARD STRIKE! COLLISION (-400)";
            } else {
                score += 150;
                passenger_satisfaction += 10.0f;
                if (passenger_satisfaction > 100.0f) passenger_satisfaction = 100.0f;
                status_msg = "SUCCESSFULLY CLEARED TRACK HAZARD!";
            }
            hazard_active = false;
        }

        float current_adhesion = base_adhesion + (sand_active ? 0.35f : 0.0f);
        if (current_adhesion > 1.15f) current_adhesion = 1.15f;

        if (brake > 0 && speed > 0.2f) {
            brake_air -= (brake * 3.2f) * dt;
            if (brake_air < 15.0f) brake_air = 15.0f;
        } else if (brake == 0) {
            brake_air += 9.5f * dt;
            if (brake_air > 100.0f) brake_air = 100.0f;
        }

        float tractive_demand = (throttle * pwr) / (current_adhesion * (1.0f + (speed_kmh / 45.0f)));
        if (throttle >= 3 && tractive_demand > 1.45f && !doors_open) {
            wheel_slip = true;
        } else {
            wheel_slip = false;
        }

        if (doors_open) {
            speed = 0.0f;
            wheel_slip = false;
        } else {
            float grade_force = current_gradient * 0.18f;
            float air_efficiency = 0.35f + (0.65f * (brake_air / 100.0f));
            float effective_brake = (brake * brk) * current_adhesion * air_efficiency; 
            float effective_power = (throttle * pwr) * (wheel_slip ? 0.28f : 1.0f);

            float accel = (effective_power - effective_brake - (0.012f * speed) - grade_force) / mass;
            speed += accel * dt;
            if (speed < 0.0f) speed = 0.0f;
            pos += speed * dt;
            if (pos > max_route_dist) pos = max_route_dist;
        }

        bool in_tunnel = false;
        bool on_bridge = false;
        if (level_choice == 0) {
            if (pos > 650.0f && pos < 1100.0f) on_bridge = true;
            if (pos > 2200.0f && pos < 2850.0f) in_tunnel = true;
        } else if (level_choice == 1) {
            if (pos > 600.0f && pos < 1050.0f) in_tunnel = true;
            if (pos > 2100.0f && pos < 2750.0f) on_bridge = true;
            if (pos > 4100.0f && pos < 4750.0f) in_tunnel = true;
        } else {
            if (pos > 700.0f && pos < 1350.0f) in_tunnel = true;
            if (pos > 2500.0f && pos < 3150.0f) on_bridge = true;
            if (pos > 4400.0f && pos < 5150.0f) in_tunnel = true;
            if (pos > 6200.0f && pos < 6850.0f) on_bridge = true;
        }

        if (in_tunnel && !prev_in_tunnel) status_msg = "TUNNEL ZONE - HEADLIGHT ON";
        else if (!in_tunnel && prev_in_tunnel) status_msg = "EXITING TUNNEL";
        if (on_bridge && !prev_on_bridge) status_msg = "CROSSING RIVER STEEL BRIDGE";
        else if (!on_bridge && prev_on_bridge) status_msg = "CLEARED BRIDGE SPAN";
        prev_in_tunnel = in_tunnel;
        prev_on_bridge = on_bridge;

        ai_train_dist -= (speed + 22.0f) * dt;
        if (ai_train_dist < -45.0f) {
            ai_train_dist = 1100.0f + fmodf(elapsed * 37.0f, 500.0f);
        }

        elapsed += dt;
        tie_offset += speed * dt * 4.0f;
        if (tie_offset > 20.0f) tie_offset -= 20.0f;

        scenery_offset += speed * dt * 2.5f;
        if (scenery_offset > 100.0f) scenery_offset -= 100.0f;

        if (fabsf(dist_to_stn) <= 18.0f && speed_kmh < 1.0f && !at_station && next_stn < num_stations) {
            at_station = true;
            speed = 0.0f;
            brake = 3;
            status_msg = "STOPPED. PRESS [ALPHA] FOR DOORS";
        } else if (!at_station && dist_to_stn < -25.0f && next_stn < num_stations) {
            score -= 300;
            safety_infractions++;
            passenger_satisfaction -= 25.0f;
            status_msg = "STATION OVERSHOT! (-300 PTS)";
            next_stn++;
            if (next_stn >= num_stations) break;
        }

        float current_limit = route[next_stn - 1].limit_after;
        float next_limit = route[next_stn].limit_after;
        int signal_state = 2;
        if (dist_to_stn < 400.0f) signal_state = 1;
        if (dist_to_stn < 150.0f && speed_kmh > 35.0f) signal_state = 0;

        if (signal_state == 0 && speed_kmh > 15.0f) {
            if (atp_timer > 40 && !atp_tripped) {
                atp_tripped = true;
                score -= 150;
                safety_infractions++;
                passenger_satisfaction -= 20.0f;
                status_msg = "ATP TRIP! RED SIGNAL OVERRUN!";
            } else {
                atp_timer++;
            }
        } else {
            atp_timer = 0;
        }

        bool is_warning = false;
        if (speed_kmh > current_limit + 2.0f) {
            if (penalty_timer == 0) {
                score -= 15;
                safety_infractions++;
                passenger_satisfaction -= 3.0f;
                penalty_timer = 20;
            }
            status_msg = "OVERSPEED WARNING! SLOW DOWN!";
            is_warning = true;
        } else if (penalty_timer > 0) {
            penalty_timer--;
        }

        if (passenger_satisfaction < 0.0f) passenger_satisfaction = 0.0f;

        if (wheel_slip) {
            status_msg = "WHEEL SLIP! EASE THROTTLE OR [DEL] SAND";
            is_warning = true;
        } else if (brake_air < 35.0f && brake > 0) {
            status_msg = "LOW BRAKE AIR! RELEASE TO RECHARGE";
            is_warning = true;
        } else if (alerter_active) {
            status_msg = "ALERTER! PRESS [ENTER] OR CONTROLS";
            is_warning = true;
        } else if (rain_blur > 65.0f && !wipers_on) {
            status_msg = "HEAVY RAIN! PRESS [GRAPH] WIPERS";
        }
        if (atp_tripped) is_warning = true;

        /* --- RENDERING --- */
        bool headlight_active = (time_of_day == 2 || in_tunnel);
        uint8_t sky_col = 159;
        uint8_t mtn_col = 108;
        uint8_t gnd_col = 70;
        uint8_t bed_col = 107;

        if (in_tunnel) {
            sky_col = 0;
            gnd_col = 8;
            bed_col = 24;
        } else if (time_of_day == 1) {
            sky_col = 209;
            mtn_col = 72;
            gnd_col = 36;
            bed_col = 72;
        } else if (time_of_day == 2) {
            sky_col = 16;
            mtn_col = 8;
            gnd_col = 4;
            bed_col = 36;
        } else if (weather_choice == 1) {
            sky_col = 119;
            mtn_col = 74;
            gnd_col = 37;
        }

        if (on_bridge && !in_tunnel) {
            gnd_col = (time_of_day == 2) ? 17 : 27;
        }

        gfx_SetColor(sky_col);
        gfx_FillRectangle(0, 0, 320, 112);

        if (in_tunnel) {
            gfx_SetColor(24);
            gfx_FillRectangle(0, 0, 320, 36);
            gfx_FillTriangle(0, 36, 75, 36, 0, 112);
            gfx_FillTriangle(320, 36, 245, 36, 320, 112);
            gfx_SetColor(74);
            gfx_Line(0, 112, 75, 36);
            gfx_Line(75, 36, 245, 36);
            gfx_Line(245, 36, 320, 112);
        } else {
            if (time_of_day == 2) {
                gfx_SetColor(231);
                gfx_FillCircle(255, 32, 9);
                gfx_SetColor(sky_col);
                gfx_FillCircle(259, 30, 8);
                gfx_SetColor(255);
                gfx_SetPixel(45, 25); gfx_SetPixel(95, 40); gfx_SetPixel(140, 22);
                gfx_SetPixel(195, 35); gfx_SetPixel(285, 48); gfx_SetPixel(75, 52);
            }

            gfx_SetColor(mtn_col);
            gfx_FillTriangle(0, 112, 55, 76, 125, 112);
            gfx_FillTriangle(90, 112, 165, 68, 240, 112);
            gfx_FillTriangle(205, 112, 275, 80, 320, 112);
        }

        gfx_SetColor(gnd_col);
        gfx_FillRectangle(0, 112, 320, 52);

        if (on_bridge && !in_tunnel) {
            gfx_SetColor(time_of_day == 2 ? 25 : 159);
            for (int w = 0; w < 6; w++) {
                int wy = 118 + (w * 7);
                int wx = (int)(fmodf(scenery_offset * 1.5f + w * 53.0f, 290.0f));
                gfx_HorizLine(wx, wy, 18);
            }
        }

        gfx_SetColor(bed_col);
        gfx_FillTriangle(135, 112, 185, 112, 290, 164);
        gfx_FillTriangle(135, 112, 290, 164, 30, 164);

        if (headlight_active) {
            gfx_SetColor(231);
            gfx_FillTriangle(146, 112, 174, 112, 245, 164);
            gfx_FillTriangle(146, 112, 245, 164, 75, 164);
        }

        gfx_SetColor(headlight_active ? 40 : 72);
        for (int i = 0; i < 6; i++) {
            float t = (i * 20.0f + tie_offset) / 120.0f;
            int y = 112 + (int)(t * t * 52.0f);
            int half_w = 22 + (int)(t * t * 105.0f);
            gfx_FillRectangle(160 - half_w, y, half_w * 2, 2);
        }

        gfx_SetColor(107);
        gfx_Line(128, 112, 8, 164);
        gfx_Line(138, 112, 46, 164);

        gfx_SetColor(sand_active ? 231 : 181);
        gfx_Line(144, 112, 62, 164);
        gfx_Line(176, 112, 258, 164);
        gfx_SetColor(255);
        gfx_Line(145, 112, 64, 164);
        gfx_Line(175, 112, 256, 164);

        if (ai_train_dist < 480.0f && ai_train_dist > -30.0f) {
            float ap = 1.0f - (ai_train_dist / 480.0f);
            if (ap < 0.0f) ap = 0.0f;
            float p2 = ap * ap;
            int ay = 112 + (int)(p2 * 48.0f);
            int ax = 133 - (int)(p2 * 106.0f);
            int aw = 6 + (int)(p2 * 44.0f);
            int ah = 8 + (int)(p2 * 56.0f);

            gfx_SetColor(25);
            gfx_FillRectangle(ax - aw / 2, ay - ah, aw, ah);
            gfx_SetColor(231);
            gfx_HorizLine(ax - aw / 2, ay - ah / 2, aw);
            gfx_SetColor(16);
            gfx_FillRectangle(ax - aw / 3, ay - ah + 2, (aw * 2) / 3, ah / 3);

            gfx_SetColor(255);
            int hl_r = 1 + (int)(p2 * 3.0f);
            gfx_FillCircle(ax - aw / 4, ay - 3 - hl_r, hl_r);
            gfx_FillCircle(ax + aw / 4, ay - 3 - hl_r, hl_r);
        }

        float dist_to_hazard = hazard_pos - pos;
        if (hazard_active && dist_to_hazard < 450.0f && dist_to_hazard > -10.0f) {
            float hp = 1.0f - (dist_to_hazard / 450.0f);
            int hy = 112 + (int)(hp * 46.0f);
            int hx = 160 + (int)(hp * 52.0f);
            int hw = 6 + (int)(hp * 32.0f);
            int hh = 8 + (int)(hp * 26.0f);

            gfx_SetColor(224);
            gfx_FillRectangle(hx - hw / 2, hy - hh, hw, hh);
            gfx_SetColor(231);
            gfx_HorizLine(hx - hw / 2, hy - hh / 2, hw);
        }

        for (int i = 0; i < 4; i++) {
            float t = fmod((i * 25.0f + scenery_offset), 100.0f) / 100.0f;
            float p = t * t;
            int ty = 112 + (int)(p * 48.0f);

            if (in_tunnel) {
                int lx = 115 - (int)(p * 105.0f);
                int rx = 205 + (int)(p * 105.0f);
                int ly = 84 + (int)(p * 25.0f);
                gfx_SetColor(231);
                gfx_FillRectangle(lx, ly, 3, 2);
                gfx_FillRectangle(rx, ly, 3, 2);
            } else if (on_bridge) {
                int lx = 118 - (int)(p * 106.0f);
                int rx = 202 + (int)(p * 106.0f);
                int bh = 18 + (int)(p * 64.0f);
                gfx_SetColor(224);
                gfx_FillRectangle(lx - 1, ty - bh, 3, bh);
                gfx_FillRectangle(rx - 1, ty - bh, 3, bh);
                gfx_HorizLine(lx, ty - bh, rx - lx);
            } else {
                int th = 6 + (int)(p * 26.0f);
                int tw = 4 + (int)(p * 14.0f);

                int lx = 104 - (int)(p * 96.0f);
                gfx_SetColor(time_of_day == 2 ? 0 : 72);
                gfx_FillRectangle(lx - 1, ty - 2, 2, 3);
                gfx_SetColor(time_of_day == 2 ? 4 : 38);
                gfx_FillTriangle(lx, ty - th, lx - tw, ty - 2, lx + tw, ty - 2);

                if (dist_to_stn > 350.0f || p < 0.45f) {
                    int rx = 198 + (int)(p * 108.0f);
                    gfx_SetColor(time_of_day == 2 ? 0 : 72);
                    gfx_FillRectangle(rx - 1, ty - 2, 2, 3);
                    gfx_SetColor(time_of_day == 2 ? 4 : 38);
                    gfx_FillTriangle(rx, ty - th, rx - tw, ty - 2, rx + tw, ty - 2);
                }
            }
        }

        if (whistle_active && dist_to_whistle < 450.0f && dist_to_whistle > 10.0f) {
            float wp = 1.0f - (dist_to_whistle / 450.0f);
            int wy = 112 + (int)(wp * 42.0f);
            int wx = 122 - (int)(wp * 54.0f);

            gfx_SetColor(181);
            gfx_VertLine(wx, wy - 14, 14);
            gfx_SetColor(255);
            gfx_FillRectangle(wx - 5, wy - 22, 11, 10);
            gfx_SetTextFGColor(0);
            gfx_PrintStringXY("W", wx - 3, wy - 21);
        }

        float vis_range = 450.0f - (rain_blur * 2.8f);
        if (dist_to_stn < vis_range && dist_to_stn > 20.0f && next_limit > 0.0f) {
            float sp = 1.0f - (dist_to_stn / 450.0f);
            int sy = 112 + (int)(sp * 42.0f);
            int sx = 188 + (int)(sp * 72.0f);
            int post_h = 8 + (int)(sp * 16.0f);

            gfx_SetColor(181);
            gfx_VertLine(sx, sy - post_h, post_h);
            gfx_SetColor(255);
            gfx_FillCircle(sx, sy - post_h - 4, 4 + (int)(sp * 6.0f));
            gfx_SetColor(224);
            gfx_Circle(sx, sy - post_h - 4, 4 + (int)(sp * 6.0f));

            if (sp > 0.45f) {
                char lim_sign[8];
                sprintf(lim_sign, "%2.0f", next_limit);
                gfx_SetTextFGColor(0);
                gfx_PrintStringXY(lim_sign, sx - 6, sy - post_h - 8);
            }
        }

        if (route[next_stn].is_junction && dist_to_stn < 350.0f && dist_to_stn > 0.0f) {
            gfx_SetColor(231);
            gfx_FillRectangle(154, 126, 12, 14);
            gfx_SetColor(24);
            gfx_FillRectangle(52, 26, 216, 14);
            gfx_SetTextFGColor(231);
            gfx_PrintStringXY("JUNCTION: [<] MAIN  [>] BRANCH", 58, 29);
        }

        if (weather_choice == 1 && !in_tunnel) {
            gfx_SetColor(222);
            for (int r = 0; r < 16; r++) {
                int rx = (int)(fmod(elapsed * 165.0f + r * 23.0f, 320.0f));
                int ry = (int)(fmod(elapsed * 240.0f + r * 17.0f, 155.0f));
                gfx_Line(rx, ry, rx - 3, ry + 7);
            }
            int num_drops = (int)(rain_blur / 3.0f);
            gfx_SetColor(159);
            for (int d = 0; d < num_drops; d++) {
                int dx = 25 + ((d * 73) % 270);
                int dy = 18 + ((d * 41) % 130);
                gfx_FillCircle(dx, dy, 2);
            }
        }

        gfx_SetColor(0);
        gfx_FillRectangle(68, 82, 3, 35);
        gfx_SetColor(24);
        gfx_FillRectangle(62, 72, 15, 26);
        gfx_SetColor(181);
        gfx_Rectangle(62, 72, 15, 26);
        gfx_SetColor(signal_state == 0 ? 224 : 40);
        gfx_FillCircle(69, 78, 3);
        gfx_SetColor(signal_state == 1 ? 231 : 56);
        gfx_FillCircle(69, 85, 3);
        gfx_SetColor(signal_state == 2 ? 192 : 24);
        gfx_FillCircle(69, 92, 3);

        if (dist_to_stn < 350.0f && dist_to_stn > -35.0f) {
            float p = 1.0f - (dist_to_stn / 350.0f);
            if (p > 0.0f) {
                int py = 112 + (int)(p * 44.0f);
                int pw = 10 + (int)(p * 56.0f);
                int px = 184 + (int)(p * 58.0f);
                int canopy_h = 6 + (int)(p * 14.0f);

                gfx_SetColor(181);
                gfx_FillRectangle(px, py - 5, pw, 7);
                gfx_SetColor(doors_open ? 192 : 231);
                gfx_HorizLine(px, py - 5, pw);

                gfx_SetColor(24);
                gfx_VertLine(px + 4, py - 5 - canopy_h, canopy_h);
                gfx_VertLine(px + pw - 5, py - 5 - canopy_h, canopy_h);
                gfx_SetColor(headlight_active ? 231 : 224);
                gfx_FillRectangle(px - 2, py - 7 - canopy_h, pw + 4, 3);
            }
        }

        if (wipers_on) {
            float swing = sinf(wiper_phase) * 0.65f;
            int w1_bx = 95, w1_by = 161;
            int w2_bx = 225, w2_by = 161;
            int w_len = 86;

            int w1_tx = w1_bx + (int)(sinf(swing) * w_len);
            int w1_ty = w1_by - (int)(cosf(swing) * w_len);
            int w2_tx = w2_bx + (int)(sinf(swing) * w_len);
            int w2_ty = w2_by - (int)(cosf(swing) * w_len);

            gfx_SetColor(16);
            gfx_Line(w1_bx, w1_by, w1_tx, w1_ty);
            gfx_Line(w1_bx + 1, w1_by, w1_tx + 1, w1_ty);
            gfx_Line(w2_bx, w2_by, w2_tx, w2_ty);
            gfx_Line(w2_bx + 1, w2_by, w2_tx + 1, w2_ty);
        }

        gfx_SetColor(16);
        gfx_FillRectangle(0, 0, 320, 10);
        gfx_FillTriangle(0, 10, 18, 10, 0, 162);
        gfx_FillTriangle(320, 10, 302, 10, 320, 162);
        gfx_SetColor(74);
        gfx_Line(18, 10, 0, 162);
        gfx_Line(302, 10, 320, 162);
        gfx_HorizLine(0, 10, 320);

        /* --- DASHBOARD & CRT CONTROLS --- */
        gfx_SetColor(16);
        gfx_FillRectangle(0, 162, 320, 78);
        gfx_SetColor(181);
        gfx_HorizLine(0, 162, 320);
        gfx_SetColor(74);
        gfx_HorizLine(0, 163, 320);

        /* Left Telemetry Card */
        gfx_SetColor(24);
        gfx_FillRectangle(4, 166, 152, 56);
        gfx_SetColor(74);
        gfx_Rectangle(4, 166, 152, 56);

        char lim_buf[24], nxt_lim_buf[24], line2[48], line3[48];
        gfx_SetTextFGColor(255);
        sprintf(lim_buf, "LIM:%2.0f", current_limit);
        gfx_PrintStringXY(lim_buf, 8, 170);

        if (next_limit <= 0.0f) {
            gfx_SetTextFGColor(224);
            sprintf(nxt_lim_buf, "NXT:END");
        } else {
            if (next_limit < current_limit) gfx_SetTextFGColor(231);
            else if (next_limit > current_limit) gfx_SetTextFGColor(192);
            else gfx_SetTextFGColor(200);
            sprintf(nxt_lim_buf, "NXT:%2.0f", next_limit);
        }
        gfx_PrintStringXY(nxt_lim_buf, 62, 170);

        float time_rem = route[next_stn].target_time - elapsed;
        char tt_buf[24];
        if (time_rem >= 0.0f) {
            int mins = (int)(time_rem / 60.0f);
            int secs = (int)(fmodf(time_rem, 60.0f));
            gfx_SetTextFGColor(time_rem < 10.0f ? 231 : 192);
            sprintf(tt_buf, "TGT:%d:%02d", mins, secs);
        } else {
            float late = -time_rem;
            int mins = (int)(late / 60.0f);
            int secs = (int)(fmodf(late, 60.0f));
            gfx_SetTextFGColor(224);
            sprintf(tt_buf, "LATE+%d:%02d", mins, secs);
        }
        gfx_PrintStringXY(tt_buf, 8, 182);

        /* Passenger Satisfaction percentage on Row 2 right side */
        if (passenger_satisfaction >= 75.0f) gfx_SetTextFGColor(192);
        else if (passenger_satisfaction >= 40.0f) gfx_SetTextFGColor(255);
        else gfx_SetTextFGColor(224);
        sprintf(line2, "PAS:%3.0f%%", passenger_satisfaction);
        gfx_PrintStringXY(line2, 82, 182);

        if (at_station) {
            gfx_SetTextFGColor(192);
            sprintf(line3, "DOOR:%-5s DWL:%.1fs", doors_open ? "OPEN" : "SHUT", dwell_timer);
        } else {
            gfx_SetTextFGColor(231);
            sprintf(line3, "STN:%-7s %4.0fM", route[next_stn].name, dist_to_stn);
        }
        gfx_PrintStringXY(line3, 8, 194);

        int map_x = 8;
        int map_y = 208;
        int map_w = 144;
        gfx_SetColor(16);
        gfx_FillRectangle(map_x, map_y, map_w, 8);
        gfx_SetColor(107);
        gfx_HorizLine(map_x, map_y + 4, map_w);
        for (int i = 0; i < num_stations; i++) {
            int stn_x = map_x + (int)((route[i].distance / max_route_dist) * map_w);
            gfx_SetColor(255);
            gfx_VertLine(stn_x, map_y + 1, 6);
        }
        int train_map_x = map_x + (int)((pos / max_route_dist) * map_w);
        gfx_SetColor(224);
        gfx_FillCircle(train_map_x, map_y + 4, 3);

        /* Center Controls Card */
        gfx_SetColor(24);
        gfx_FillRectangle(160, 166, 88, 56);
        gfx_SetColor(74);
        gfx_Rectangle(160, 166, 88, 56);

        gfx_SetTextFGColor(222);
        gfx_PrintStringXY("THR", 164, 170);
        gfx_PrintStringXY("BRK", 188, 170);
        gfx_PrintStringXY("AIR", 212, 170);

        gfx_SetColor(16);
        gfx_FillRectangle(166, 180, 12, 26);
        if (throttle > 0) {
            int th_h = (throttle * 26) / 4;
            gfx_SetColor(wheel_slip ? 224 : 192);
            gfx_FillRectangle(166, 206 - th_h, 12, th_h);
        }
        gfx_SetColor(181);
        gfx_Rectangle(166, 180, 12, 26);

        gfx_SetColor(16);
        gfx_FillRectangle(190, 180, 12, 26);
        if (brake > 0) {
            int br_h = (brake * 26) / 3;
            gfx_SetColor(224);
            gfx_FillRectangle(190, 206 - br_h, 12, br_h);
        }
        gfx_SetColor(181);
        gfx_Rectangle(190, 180, 12, 26);

        gfx_SetColor(16);
        gfx_FillRectangle(214, 180, 12, 26);
        int air_h = (int)((brake_air / 100.0f) * 26.0f);
        gfx_SetColor(brake_air < 40.0f ? 224 : 31);
        gfx_FillRectangle(214, 206 - air_h, 12, air_h);
        gfx_SetColor(181);
        gfx_Rectangle(214, 180, 12, 26);

        char mech_buf[24];
        if (wheel_slip) {
            gfx_SetTextFGColor(224);
            gfx_PrintStringXY("SLIP!", 164, 210);
        } else if (alerter_active) {
            gfx_SetTextFGColor(224);
            gfx_PrintStringXY("ALERT!", 164, 210);
        } else {
            gfx_SetTextFGColor(sand_active ? 231 : 200);
            sprintf(mech_buf, "SND:%3.0f%%", sand_amount);
            gfx_PrintStringXY(mech_buf, 164, 210);
        }

        /* Right Speedometer Gauge */
        gfx_SetColor(24);
        gfx_FillRectangle(252, 166, 64, 56);
        gfx_SetColor(74);
        gfx_Rectangle(252, 166, 64, 56);

        int cx = 284;
        int cy = 188;
        int radius = 19;

        gfx_SetColor(181);
        gfx_Circle(cx, cy, radius);
        gfx_SetColor(0);
        gfx_FillCircle(cx, cy, radius - 1);

        for (int t = 0; t <= 6; t++) {
            float tick_ang = 3.14159f * 0.75f - ((t / 6.0f) * 3.14159f * 1.5f);
            int tx1 = cx + (int)(cos(tick_ang) * (radius - 4));
            int ty1 = cy - (int)(sin(tick_ang) * (radius - 4));
            int tx2 = cx + (int)(cos(tick_ang) * (radius - 1));
            int ty2 = cy - (int)(sin(tick_ang) * (radius - 1));
            gfx_SetColor(t >= 5 ? 224 : 255);
            gfx_Line(tx1, ty1, tx2, ty2);
        }

        float speed_ratio = speed_kmh / 120.0f;
        if (speed_ratio > 1.0f) speed_ratio = 1.0f;
        float needle_angle = 3.14159f * 0.75f - (speed_ratio * 3.14159f * 1.5f);
        int nx = cx + (int)(cos(needle_angle) * (radius - 4));
        int ny = cy - (int)(sin(needle_angle) * (radius - 4));

        gfx_SetColor(224);
        gfx_Line(cx, cy, nx, ny);
        gfx_SetColor(255);
        gfx_FillCircle(cx, cy, 2);

        char spd_str[16];
        sprintf(spd_str, "%3.0f KMH", speed_kmh);
        gfx_SetTextFGColor(is_warning ? 224 : 255);
        gfx_PrintStringXY(spd_str, 256, 211);

        /* Status Ticker Banner */
        gfx_SetColor(is_warning ? 224 : 24);
        gfx_FillRectangle(4, 224, 312, 13);
        gfx_SetTextFGColor(is_warning ? 255 : 231);
        gfx_PrintStringXY(status_msg, 8, 227);

        gfx_SwapDraw();
    }

    gfx_End();
    return 0;
}