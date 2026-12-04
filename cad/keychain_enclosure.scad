// ============================================================================
// Long-Distance Duo Keychain Enclosure (36.0 x 45.0 x 22.0 mm)
// Zero-Collision 5-Part Revision:
//   - OLED wire slot sits strictly inside OLED pocket (no stair or motor clash)
//   - Clean print_plate spacing (no battery_divider / keyring loop overlap)
//   - Fits 502535 LiPo (5.0 x 25.0 x 35.0 mm) + TP4056 + ESP32-C3 Super Mini
// ============================================================================

/* [Render Mode] */
mode = "print_plate"; // ["print_plate", "assembled"]

/* [Printer Tolerance & Shell] */
$fn = 48;
tol         = 0.22;   // Fit clearance for 0.4 mm FDM nozzle
wall        = 2.0;    // Outer perimeter wall thickness
corner_r    = 4.0;    // Outer corner fillet radius

/* [Outer Body Dimensions] */
box_w       = 36.0;   // X width (+1 mm clears OLED slot from coin motor ring)
box_h       = 45.0;   // Y height (fits 35 mm long 502535 LiPo + PCM)
front_z     = 15.0;   // Front housing height (OLED + mid_tray + TP4056 + ESP32-C3)
lid_tray_z  = 7.0;    // Back lid thickness (1.4 mm back wall + 5.6 mm open tray)
lid_deck_z  = 1.2;    // Battery isolation plate thickness
lid_lip_z   = 2.0;    // Snap-fit lip engagement depth

/* [0.96" OLED Dimensions (Standard 4-pin SSD1306)] */
oled_pcb_w    = 27.8; // Snug fit for 27.3 mm PCB
oled_pcb_h    = 28.2; // Snug fit for 27.8 mm PCB
oled_y_off    = -2.5; // Shifts PCB slightly down so active glass centers cleanly
oled_pocket_z = 2.8;  // PCB + glass recess depth
front_face_z  = 1.4;  // Front bezel thickness
win_w         = 22.2; // Tight window for 21.74 mm active pixel area
win_h         = 11.4; // Tight window for 10.86 mm active pixel area
win_y_off     = 1.4;  // Vertical offset of active glass relative to OLED PCB center

/* [Internal Z Levels] */
oled_z0   = front_face_z;                 // 1.4 mm
bay_z0    = front_face_z + oled_pocket_z; // 4.2 mm (mid_tray rests here)
tray_base = 1.0;                          // mid_tray floor thickness
comp_z0   = bay_z0 + tray_base;           // 5.2 mm (TP4056 / Motor / Switch floor)

// ============================================================================
// Helper Modules
// ============================================================================

module rounded_box(w, h, d, r) {
    hull() {
        for (x = [r, w - r], y = [r, h - r]) {
            translate([x, y, 0])
                cylinder(h = d, r = r);
        }
    }
}

module stadium_slot(w, h, d) {
    r = min(w, h) / 2;
    hull() {
        translate([-(w/2 - r), 0, 0]) cylinder(h = d, r = r);
        translate([ (w/2 - r), 0, 0]) cylinder(h = d, r = r);
    }
}

// ============================================================================
// Part 1: Front Body (100% Open Inside — Drop OLED Straight In)
// ============================================================================

module front_body() {
    bay_h = front_z - bay_z0; // 10.8 mm electronics bay height
    tp_x  = 11.75;            // Center X of TP4056 USB-C port

    oled_cy = box_h / 2 + oled_y_off; // 20.0 mm

    difference() {
        union() {
            // 1. Main outer shell
            rounded_box(box_w, box_h, front_z, corner_r);

            // 2. Reinforced top keyring loop (flush on Z=0 print bed for support-free printing)
            translate([box_w / 2, box_h + 2.4, 0]) {
                difference() {
                    hull() {
                        cylinder(h = 5.0, d = 11.2);
                        translate([-6.5, -4.5, 0])
                            cube([13.0, 3.0, 5.0]);
                    }
                    translate([0, 0, -0.5])
                        cylinder(h = 6.0, d = 5.4);
                }
            }
        }

        // 3. Tight OLED active-area viewing window (TRUE through-hole) + chamfer
        translate([box_w / 2, oled_cy + win_y_off, 0]) {
            translate([-win_w / 2, -win_h / 2, -0.5])
                cube([win_w, win_h, front_face_z + 1.0]);

            hull() {
                translate([-(win_w + 1.4) / 2, -(win_h + 1.4) / 2, -0.05])
                    cube([win_w + 1.4, win_h + 1.4, 0.01]);
                translate([-win_w / 2, -win_h / 2, 0.75])
                    cube([win_w, win_h, 0.01]);
            }
        }

        // 4. Snug, unobstructed OLED PCB pocket
        translate([(box_w - oled_pcb_w) / 2, oled_cy - oled_pcb_h / 2, oled_z0])
            cube([oled_pcb_w, oled_pcb_h, oled_pocket_z + 0.5]);

        // 5. Completely open internal electronics cavity
        translate([wall, wall, bay_z0])
            rounded_box(box_w - 2 * wall, box_h - 2 * wall, bay_h + 0.5, corner_r - 1.5);

        // 6. Bottom USB-C charging port cutout (aligned with TP4056 on mid_tray)
        tp_usb_z = comp_z0 + 2.0; // 7.2 mm
        translate([tp_x, wall + 0.5, tp_usb_z])
            rotate([90, 0, 0])
                stadium_slot(9.5, 3.7, wall + 1.0);

        // Outer USB-C plug housing relief pocket
        translate([tp_x, 0.9, tp_usb_z])
            rotate([90, 0, 0])
                stadium_slot(11.8, 6.4, 1.1);

        // 7. Right-wall Tactile Button hole + inner counterbore for captive cap
        btn_y = 22.5;
        btn_z = comp_z0 + 4.4; // 9.6 mm
        translate([box_w - wall - 0.2, btn_y, btn_z])
            rotate([0, 90, 0])
                cylinder(h = wall + 0.6, d = 3.8);
        translate([box_w - wall - 0.2, btn_y, btn_z])
            rotate([0, 90, 0])
                cylinder(h = 1.2, d = 5.4);

        // 8. Right-wall Mini SPDT Slide Switch actuator slot (SS12D00G3)
        sw_y = 11.0;
        sw_z = comp_z0 + 4.4; // 9.6 mm
        translate([box_w - wall - 0.2, sw_y - 2.4, sw_z - 1.15])
            cube([wall + 0.6, 4.8, 2.3]);

        // 9. Snap-fit lid detents on top & bottom inner walls
        for (x_pos = [8.5, box_w - 8.5]) {
            translate([x_pos - 2.5, wall - 0.55, front_z - 1.5])
                cube([5.0, 0.7, 0.85]);
            translate([x_pos - 2.5, box_h - wall - 0.15, front_z - 1.5])
                cube([5.0, 0.7, 0.85]);
        }
    }
}

// ============================================================================
// Part 2: Drop-In Mid-Tray (Zero Slot/Stair/Motor Collisions)
// ============================================================================

module mid_tray() {
    tray_w = box_w - 2 * wall - 0.5; // 31.5 mm
    tray_h = box_h - 2 * wall - 0.5; // 40.5 mm
    tray_r = max(1.5, corner_r - 1.5 - 0.25);

    off = wall + 0.25;         // 2.25 mm
    tp_x_local = 11.75 - off;  // 9.50 mm

    union() {
        // 1. Flat 1.0 mm base plate with OLED wire slot strictly inside OLED pocket
        difference() {
            rounded_box(tray_w, tray_h, tray_base, tray_r);

            // OLED pads sit at X_local ~11.9..19.6, Y_local ~29.8 (stair is at 31.85)
            translate([10.6, 29.1, -0.5])
                cube([9.6, 2.5, tray_base + 1.0]);
        }

        // 2. Tier 1 TP4056 Rails (17.4 mm gap) + Tier 2 ESP32-C3 Shelf (Z = 5.6 local)
        // Left rail
        translate([0.0, 0.0, tray_base])
            cube([0.8, 28.0, 4.6]);

        // Right rail
        translate([18.2, 0.0, tray_base])
            cube([1.4, 28.0, 4.6]);

        // Right outer retaining lip for Tier 2 ESP32-C3 (anchored on top of right rail)
        translate([18.8, 4.0, tray_base + 4.6])
            cube([0.8, 24.0, 2.4]);

        // Hard rear backstop for TP4056 & ESP32-C3 (Y_local = 28.0..29.0, clear of slot)
        translate([tp_x_local - 6.0, 28.0, tray_base])
            cube([12.0, 1.0, 6.8]);

        // 3. 10x3 mm Coin Vibration Motor Ring (Top-right, cleanly clears wire slot)
        mot_x = 25.6;
        mot_y = 34.6;
        translate([mot_x, mot_y, tray_base]) {
            difference() {
                cylinder(h = 3.2, d = 11.8);
                translate([0, 0, -0.5])
                    cylinder(h = 4.2, d = 10.3);
                // Wire exit notch pointing straight down toward motor driver zone
                translate([-2.5, -6.5, -0.5])
                    cube([5.0, 6.0, 4.2]);
            }
        }

        // 4. 6x6 mm Tactile Switch U-Bracket Cradle (Right edge, mid)
        btn_y_local = 22.5 - off; // 20.25 mm
        translate([tray_w - 5.6, btn_y_local + 3.25, tray_base])
            cube([5.6, 1.2, 6.0]);
        translate([tray_w - 5.6, btn_y_local - 3.25 - 1.2, tray_base])
            cube([5.6, 1.2, 6.0]);

        // 5. SS12D00G3 Slide Switch Pocket Walls (Right edge, lower)
        sw_y_local = 11.0 - off; // 8.75 mm
        translate([tray_w - 4.2, sw_y_local + 4.55, tray_base])
            cube([4.2, 1.2, 6.0]);
        translate([tray_w - 4.2, sw_y_local - 4.55 - 1.2, tray_base])
            cube([4.2, 1.2, 6.0]);
    }
}

// ============================================================================
// Part 3: Open Back Battery Cover (Drop 502535 LiPo Straight In)
// ============================================================================

module back_cover() {
    bat_w = 26.8;             // Fits 25.0 mm wide 502535 cell + margin
    bat_h = 37.8;             // Fits 35.0 mm long 502535 cell + 2.8 mm PCM & wires (clears 37.96 mm lip)
    bat_d = lid_tray_z - 1.4; // 5.6 mm depth for 5.0 mm thick cell

    lip_w = box_w - 2 * (wall + tol);
    lip_h = box_h - 2 * (wall + tol);
    lip_r = max(1.5, corner_r - wall - tol);

    union() {
        difference() {
            rounded_box(box_w, box_h, lid_tray_z, corner_r);

            translate([(box_w - bat_w) / 2, (box_h - bat_h) / 2, 1.4])
                rounded_box(bat_w, bat_h, bat_d + 0.5, 2.0);

            // Fingernail pry notch on left edge
            translate([-0.2, box_h / 2 - 4.0, lid_tray_z - 1.2])
                cube([1.1, 8.0, 1.4]);
        }

        translate([wall + tol, wall + tol, lid_tray_z]) {
            difference() {
                rounded_box(lip_w, lip_h, lid_lip_z, lip_r);
                translate([1.3, 1.3, -0.5])
                    rounded_box(lip_w - 2.6, lip_h - 2.6, lid_lip_z + 1.0, max(1.0, lip_r - 1.3));
            }
        }

        for (x_pos = [8.5, box_w - 8.5]) {
            translate([x_pos - 2.3, wall + tol - 0.35, lid_tray_z + 0.65])
                cube([4.6, 0.45, 0.75]);
            translate([x_pos - 2.3, box_h - wall - tol - 0.1, lid_tray_z + 0.65])
                cube([4.6, 0.45, 0.75]);
        }
    }
}

// ============================================================================
// Part 4: Separate Flat Battery Isolation Plate
// ============================================================================

module battery_divider() {
    lip_w = box_w - 2 * (wall + tol);
    lip_h = box_h - 2 * (wall + tol);
    div_w = lip_w - 3.0;
    div_h = lip_h - 3.0;

    difference() {
        rounded_box(div_w, div_h, lid_deck_z, 1.5);

        translate([5.5, div_h - 4.5, -0.5])
            stadium_slot(5.0, 3.2, lid_deck_z + 1.0);
    }
}

// ============================================================================
// Part 5: Captive Tactile Button Cap
// ============================================================================

module button_cap() {
    cylinder(h = 1.0, d = 4.9);
    translate([0, 0, 1.0])
        cylinder(h = 2.3, d = 3.35);
}

// ============================================================================
// Scene Layout (Cleanly Spaced Print Plate)
// ============================================================================

if (mode == "print_plate") {
    front_body();

    translate([box_w + 8.0, 0, 0])
        mid_tray();

    translate([2 * (box_w + 8.0), 0, 0])
        back_cover();

    // Placed above mid_tray so it stays well clear of front_body's keyring loop
    translate([box_w + 8.0, box_h + 6.0, 0])
        battery_divider();

    translate([2 * (box_w + 8.0) + 12.0, box_h + 14.0, 0])
        button_cap();
} else {
    color("DimGray", 0.45)
        front_body();

    color("DarkOrange", 0.8)
        translate([wall + 0.25, wall + 0.25, bay_z0])
            mid_tray();

    color("SteelBlue")
        translate([box_w - wall - 1.0, 22.5, comp_z0 + 4.4])
            rotate([0, 90, 0])
                button_cap();

    color("Gold", 0.7)
        translate([(box_w - (box_w - 2*(wall + tol) - 3.0))/2,
                   (box_h - (box_h - 2*(wall + tol) - 3.0))/2,
                   front_z - lid_deck_z])
            battery_divider();

    color("SlateGray", 0.35)
        translate([0, box_h, front_z + lid_tray_z])
            rotate([180, 0, 0])
                back_cover();
}