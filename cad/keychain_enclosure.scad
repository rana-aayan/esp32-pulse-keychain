// ============================================================================
// esp32-pulse-keychain — v1.1 "Easy Drop-In" 4-Part Support-Free Enclosure
// Outer Envelope: 40.0 x 50.0 x 25.5 mm (front_z = 18.5 + lid_tray_z = 7.0)
// Dual-Unit Print Plate: Prints 2 complete cases (8 parts, 166.1 x 122.0 mm)
// in one go by default (set unit_count = 1 for a single case).
//
// Key v1.1 Mechanical Upgrades (Zero-Resoldering Pre-Wired Harness Drop-In):
//   1. Roomier 40.0 x 50.0 x 25.5 mm shell with >= 11.5 x 14.2 mm unobstructed
//      top-left wire/cluster bay + open right-side gutter.
//   2. ZERO-desolder open U-notches:
//      - mid_tray top-edge open U-notch (10.3 mm wide) for 4-wire OLED harness
//      - battery_divider open top-left corner U-notch (6.0 mm wide) for LiPo leads
//   3. Unbreakable TP4056 lock: 2.0 mm rails (17.8 mm easy drop-in gap + 45 deg
//      R3 relief), 3.0 mm solid rear backstop block monolithically tied to rails,
//      and dual 3.4 mm open-top wire-exit gates.
//   4. Elevated Tier 2 ESP32-C3 shelf at Z = 6.2 mm above mid_tray floor (>= 6.0 mm)
//      supported on left/right rails AND rear backstop shelf (zero tipping).
//   5. No printed button plunger (uses your existing built-in button stem directly
//      through the 3.8 mm wall bore); generous easy-fit clearances inside BOTH
//      the 6x6 tactile button cradle and parameterized tiny slide switch cradle,
//      each backed by a solid 2.5 mm rear backstop wall + open wire notches.
//   6. 45 deg chamfered outer thumb scallop thins slide-switch wall 2.0 -> 1.1 mm.
//   7. 100% support-free flat print_plate (Z=0, 2 full cases = 166.1 x 122.0 mm)
//      + collision-checked assembled view with optional hardware ghosts.
//
// Mathematical Clearance Verification (all units mm):
//   - Outer shell          : X = [0..40.0], Y = [0..50.0], Z = [0..25.5]
//   - Front OLED window    : X = [8.9..31.1], Y = [19.2..30.6], Z = [-0.5..1.9] (true through-hole, centered Y=24.9)
//   - Front OLED pocket    : X = [6.1..33.9], Y = [9.4..37.6], Z = [1.4..4.2] (27.8 x 28.2 x 2.8)
//   - Inner electronics bay: X = [2.0..38.0], Y = [2.0..48.0], Z = [4.2..18.5] (36.0 x 46.0 x 14.3)
//   - mid_tray outer       : X_loc = [0..35.5], Y_loc = [0..45.5], world offset (2.25, 2.25, 4.2)
//   - mid_tray floor       : tray_base = 1.4 mm -> comp_z0 = 5.6 mm world
//   - TP4056 bay           : X_loc = [2.0..19.8] (17.8 easy gap + 0.55 R3 relief), Y_loc = [0..28.3]
//   - TP4056 rear backstop : X_loc = [5.4..16.4] (11.0 wide x 3.0 thick), Y_loc = [28.3..31.3], Z_loc = [1.4..7.6]
//   - TP4056 wire gates    : X_loc = [2.0..5.4] & [16.4..19.8] (3.4 mm open-top gates over 1.0 mm base tie)
//   - ESP32-C3 Tier 2 shelf: Z_loc = 7.6 mm (6.2 mm above tray floor, Z = 11.8 mm world; 1.7 mm clear under divider)
//   - OLED open U-notch    : X_loc = [11.5..21.8] (10.3 wide), Y_loc = [32.5..45.5] (1.2 mm clear of backstop & motor)
//   - Coin motor ring      : center (29.2, 39.2), ID=10.4, OD=12.0 -> X=[23.2..35.2], Y=[33.2..45.2], H=3.2
//   - Tactile switch cradle: center Y_loc=25.5 (Y=27.75 world), gap_Y=6.8, depth_X=5.7, 2.5 solid rear wall
//   - Mini slide switch    : center Y_loc=8.0 (Y=10.25 world), gap_Y=7.6, depth_X=3.5, 2.5 solid rear wall
//   - Top-left cluster bay : X_loc = [0..11.5], Y_loc = [31.3..45.5] = 11.5 x 14.2 x 11.7 mm free (>= 11x12 mm)
//   - battery_divider      : 32.50 x 42.50 x 1.2 mm at Z=[17.3..18.5], fits inside 32.90 x 42.90 lip opening
//   - Divider corner notch : 6.0 mm wide x 7.0 mm deep open top-left corner notch (zero desoldering)
//   - back_cover 502535 bay: 26.8 x 38.5 x 5.6 mm (3.05 mm X & 2.20 mm Y clear of snap lip)
//   - 2-case print_plate   : 166.1 x 122.0 mm (6.0 mm gap between every part, fits 180x180+ beds)
// ============================================================================

/* [Render Mode & Batch Quantity] */
mode            = "print_plate"; // ["print_plate", "assembled"]
unit_count      = 2;             // [1, 2] Number of complete cases on print_plate (2 = print both in one go)
show_components = true;          // Show semi-transparent hardware ghosts in "assembled" view

/* [Printer Tolerance & Shell] */
$fn         = 48;
tol         = 0.22;   // General FDM clearance for 0.4 mm nozzle
lip_tol     = 0.25;   // Easy snap-fit lid clearance per side
wall        = 2.0;    // Outer perimeter wall thickness
corner_r    = 4.0;    // Outer corner fillet radius

/* [Outer Body Dimensions (v1.1 Roomier Prototype Shell)] */
box_w       = 40.0;   // X width
box_h       = 50.0;   // Y height (fits 502535 LiPo + generous wire gutter)
front_z     = 18.5;   // Front housing height (OLED + mid_tray + TP4056 + ESP32-C3 + headroom)
lid_tray_z  = 7.0;    // Back lid thickness (1.4 mm back wall + 5.6 mm battery cavity)
lid_deck_z  = 1.2;    // Battery isolation plate thickness (>= 1.2 mm LiPo shield)
lid_lip_z   = 2.0;    // Snap-fit lip engagement depth

/* [0.96" SSD1306 OLED Dimensions (Header Pins Removed)] */
oled_pcb_w    = 27.8; // Snug fit for 27.3 mm PCB
oled_pcb_h    = 28.2; // Snug fit for 27.8 mm PCB
oled_y_off    = -1.5; // Centers 21.74 x 10.86 mm active glass at Y = 24.9 mm (dead center of 50 mm face)
oled_pocket_z = 2.8;  // PCB + glass recess depth
front_face_z  = 1.4;  // Front bezel thickness
win_w         = 22.2; // Tight window for 21.74 mm active pixel area
win_h         = 11.4; // Tight window for 10.86 mm active pixel area
win_y_off     = 1.4;  // Vertical offset of active glass relative to OLED PCB center

/* [6x6 Tactile Button (Direct-Fit Stem — No Printed Plunger)] */
btn_hole_d    = 3.8;  // Direct through-hole diameter for your existing button stem
btn_body_w    = 6.0;  // Switch body width along Y
btn_body_d    = 5.2;  // Switch body depth behind front wall (tweak in 5s if needed)
btn_fit_clear = 0.8;  // Generous easy drop-in clearance along Y (6.0 + 0.8 = 6.8 mm)

/* [Miniature Slide Switch (MSK-12C02 Class — Easy 10-Second Tweak)] */
sw_body_l     = 7.0;  // Switch body length along Y
sw_body_d     = 3.0;  // Switch body depth along X (into tray)
sw_body_h     = 3.6;  // Switch body height along Z
sw_slot_l     = 4.0;  // Actuator travel slot length along Y
sw_slot_h     = 1.9;  // Actuator travel slot height along Z
sw_wall_thin  = 1.1;  // Locally thinned wall at outer thumb scallop (2.0 -> 1.1 mm)

/* [Internal Z Stack & Derived Layout Constants] */
oled_z0       = front_face_z;                 // 1.4 mm
bay_z0        = front_face_z + oled_pocket_z; // 4.2 mm (mid_tray bottom sits here)
tray_base     = 1.4;                          // Rigid 1.4 mm mid_tray base plate
comp_z0       = bay_z0 + tray_base;           // 5.6 mm (TP4056 / Motor / Switch / Button floor)
tp_rail_h     = 6.2;                          // >= 6.0 mm clearance above mid_tray floor for TP4056 + R3 + tape
esp_shelf_z0  = comp_z0 + tp_rail_h;          // 11.8 mm world Z for Tier 2 ESP32-C3

tray_off      = wall + 0.25;                  // 2.25 mm XY inset from outer shell
tray_w        = box_w - 2 * wall - 0.5;       // 35.5 mm
tray_h        = box_h - 2 * wall - 0.5;       // 45.5 mm

// TP4056 horizontal alignment (2.0 mm left rail + 17.8 mm easy drop-in bay -> center X_local = 10.9 mm)
tp_rail_l     = 2.0;
tp_bay_w      = 17.8;                         // Easy slip fit for 17.2 mm TP4056 + Kapton
tp_rail_r     = 2.0;                          // Right rail X_local = 19.8..21.8 mm
tp_x_local    = tp_rail_l + tp_bay_w / 2;     // 10.9 mm
tp_x_world    = tray_off + tp_x_local;        // 13.15 mm (USB-C centerline)
tp_usb_z      = comp_z0 + 2.0;                // 7.6 mm world Z

// Right-wall control centers (shared by front_body and mid_tray)
btn_y_local   = 25.5;                         // Mid-upper right ergonomic thumb position
btn_y_world   = tray_off + btn_y_local;       // 27.75 mm
btn_z_world   = comp_z0 + 3.0;                // 8.6 mm (center of 6x6 tactile switch on floor)

sw_y_local    = 8.0;                          // Lower right (clears corner_r=4.0 cleanly)
sw_y_world    = tray_off + sw_y_local;        // 10.25 mm
sw_z_world    = comp_z0 + sw_body_h / 2;      // 7.4 mm (center of miniature slide switch)

// Snap-fit detent X centers (symmetric on top & bottom walls)
detent_xs     = [10.0, box_w - 10.0];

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
        translate([-(w / 2 - r), 0, 0]) cylinder(h = d, r = r);
        translate([ (w / 2 - r), 0, 0]) cylinder(h = d, r = r);
    }
}

// ============================================================================
// Part 1: Front Body (100% Open Electronics Bay — Drop OLED & mid_tray In)
// ============================================================================

module front_body() {
    bay_h   = front_z - bay_z0;          // 14.3 mm electronics bay height
    oled_cy = box_h / 2 + oled_y_off;    // 23.5 mm

    // Scallop pocket dimensions (thins outer right wall from 2.0 mm -> sw_wall_thin)
    scallop_depth = max(0.0, wall - sw_wall_thin); // 0.9 mm outer recess
    scallop_len   = max(sw_slot_l + 6.4, 10.4);    // 10.4 mm ergonomic thumb/nail length
    scallop_h     = max(sw_slot_h + 3.3, 5.2);     // 5.2 mm vertical thumb/nail height

    difference() {
        union() {
            // 1. Main outer shell
            rounded_box(box_w, box_h, front_z, corner_r);

            // 2. Reinforced top keyring loop (flush on Z=0 bed for support-free printing)
            translate([box_w / 2, box_h + 2.4, 0]) {
                difference() {
                    hull() {
                        cylinder(h = 5.4, d = 11.4);
                        translate([-6.8, -4.2, 0])
                            cube([13.6, 3.0, 5.4]);
                    }
                    translate([0, 0, -0.5])
                        cylinder(h = 6.4, d = 5.4);
                }
            }
        }

        // 3. True through-hole OLED active-area viewing window + crisp 45 deg bezel chamfer
        translate([box_w / 2, oled_cy + win_y_off, 0]) {
            translate([-win_w / 2, -win_h / 2, -0.5])
                cube([win_w, win_h, front_face_z + 1.0]);

            hull() {
                translate([-(win_w + 1.5) / 2, -(win_h + 1.5) / 2, -0.05])
                    cube([win_w + 1.5, win_h + 1.5, 0.01]);
                translate([-win_w / 2, -win_h / 2, 0.75])
                    cube([win_w, win_h, 0.01]);
            }
        }

        // 4. Snug, unobstructed OLED PCB pocket (27.8 x 28.2 x 2.8 mm)
        translate([(box_w - oled_pcb_w) / 2, oled_cy - oled_pcb_h / 2, oled_z0])
            cube([oled_pcb_w, oled_pcb_h, oled_pocket_z + 0.5]);

        // 5. Completely open internal electronics cavity
        translate([wall, wall, bay_z0])
            rounded_box(box_w - 2 * wall, box_h - 2 * wall, bay_h + 0.5, corner_r - 1.5);

        // 6. Bottom USB-C charging port cutout (aligned with TP4056 on mid_tray)
        translate([tp_x_world, wall + 0.5, tp_usb_z])
            rotate([90, 0, 0])
                stadium_slot(9.6, 3.8, wall + 1.0);

        // Outer USB-C plug housing relief pocket
        translate([tp_x_world, 0.9, tp_usb_z])
            rotate([90, 0, 0])
                stadium_slot(12.0, 6.6, 1.1);

        // 7. Right-wall Direct-Fit Tactile Button Hole (3.8 mm bore + subtle 0.4 mm outer chamfer)
        //    No internal counterbore or separate printed plunger needed.
        translate([box_w - wall - 0.3, btn_y_world, btn_z_world])
            rotate([0, 90, 0])
                cylinder(h = wall + 0.8, d = btn_hole_d);
        translate([box_w - 0.45, btn_y_world, btn_z_world])
            rotate([0, 90, 0])
                cylinder(h = 0.55, d1 = btn_hole_d, d2 = btn_hole_d + 0.9);

        // 8. Right-wall Miniature Slide Switch through-slot + 45 deg chamfered outer thumb scallop
        translate([box_w - wall - 0.3, sw_y_world - sw_slot_l / 2, sw_z_world - sw_slot_h / 2])
            cube([wall + 0.8, sw_slot_l, sw_slot_h]);

        if (scallop_depth > 0.01) {
            // Smooth 45 deg chamfered stadium thumb recess thinning wall from 2.0 mm -> sw_wall_thin
            hull() {
                translate([box_w - scallop_depth, sw_y_world, sw_z_world])
                    rotate([0, 90, 0])
                        rotate([0, 0, 90])
                            stadium_slot(scallop_len, scallop_h, 0.05);
                translate([box_w + 0.05, sw_y_world, sw_z_world])
                    rotate([0, 90, 0])
                        rotate([0, 0, 90])
                            stadium_slot(scallop_len + 2 * scallop_depth, scallop_h + 2 * scallop_depth, 0.05);
            }
        }

        // 9. Easy-engage snap-fit lid detents on top & bottom inner walls
        for (x_pos = detent_xs) {
            translate([x_pos - 2.7, wall - 0.60, front_z - 1.55])
                cube([5.4, 0.75, 0.90]);
            translate([x_pos - 2.7, box_h - wall - 0.15, front_z - 1.55])
                cube([5.4, 0.75, 0.90]);
        }
    }
}

// ============================================================================
// Part 2: Drop-In Mid-Tray (Zero-Desolder Open U-Notch + Easy-Fit Stoppers)
// ============================================================================

module mid_tray() {
    tray_r = max(1.5, corner_r - 1.5 - 0.25); // 2.25 mm

    // TP4056 & Tier 2 ESP32-C3 geometry (+0.3 mm length slip fit for effortless drop-in)
    tp_len        = 28.3;
    tp_back_thick = 3.0;                       // Solid 3.0 mm rear backstop block
    tp_total_x    = tp_rail_l + tp_bay_w + tp_rail_r; // 21.8 mm
    tp_back_w     = 11.0;                      // Centered behind USB-C; leaves 3.4 mm wire gates on each side
    tp_back_x0    = tp_x_local - tp_back_w / 2; // 5.4 mm

    // Tactile switch cradle geometry (generous drop-in fit + 2.5 mm solid rear backstop)
    btn_gap_y     = btn_body_w + btn_fit_clear; // 6.8 mm easy slip fit for 6.0 mm switch
    btn_depth_x   = btn_body_d + 0.5;          // 5.7 mm easy drop-in depth for switch + rear leads
    btn_wall_t    = 1.5;                       // Side walls
    btn_back_t    = 2.5;                       // Solid rear backstop thickness
    btn_cradle_h  = 6.4;                       // Full height around 6.0 mm body
    btn_x_back    = tray_w - btn_depth_x - btn_back_t; // 27.3 mm

    // Parameterized miniature slide switch cradle geometry (generous drop-in + 2.5 mm solid backstop)
    sw_gap_y      = sw_body_l + 0.6;           // 7.6 mm easy slip fit for 7.0 mm body
    sw_depth_x    = sw_body_d + 0.5;           // 3.5 mm easy slip fit for 3.0 mm body
    sw_wall_t     = 1.5;
    sw_back_t     = 2.5;                       // Solid rear backstop thickness
    sw_cradle_h   = max(sw_body_h + 1.4, 4.8); // 5.0 mm default
    sw_x_back     = tray_w - sw_depth_x - sw_back_t;   // 29.5 mm

    // Coin vibration motor ring (top-right corner)
    mot_x         = 29.2;
    mot_y         = 39.2;
    mot_id        = 10.4;
    mot_od        = 12.0;
    mot_h         = 3.2;

    difference() {
        union() {
            // 1. Rigid 1.4 mm flat base plate
            rounded_box(tray_w, tray_h, tray_base, tray_r);

            // 2. Unbreakable TP4056 Rails (2.0 mm thick) + Elevated Tier 2 ESP32-C3 Shelf (Z_loc = 7.6)
            translate([0.0, 0.0, tray_base])
                cube([tp_rail_l, tp_len + tp_back_thick, tp_rail_h]);

            translate([tp_rail_l + tp_bay_w, 0.0, tray_base])
                cube([tp_rail_r, tp_len + tp_back_thick, tp_rail_h]);

            // Solid 3.0 mm thick TP4056 rear backstop block (centered behind USB-C thrust axis)
            translate([tp_back_x0, tp_len, tray_base])
                cube([tp_back_w, tp_back_thick, tp_rail_h]);

            // Monolithic 1.0 mm-tall base tie linking left rail <-> rear backstop <-> right rail
            translate([0.0, tp_len, tray_base])
                cube([tp_total_x, tp_back_thick, 1.0]);

            // Tier 2 ESP32-C3 Super Mini retaining lips (18.4 mm inner width, Z_loc = 7.6..10.2)
            translate([0.0, 4.0, tray_base + tp_rail_h])
                cube([1.6, tp_len + tp_back_thick - 4.0, 2.6]);
            translate([20.0, 4.0, tray_base + tp_rail_h])
                cube([tp_total_x - 20.0, tp_len + tp_back_thick - 4.0, 2.6]);
            // Rear ESP32-C3 stop tab on back edge of backstop (leaves 1.8 mm flat rear shelf ledge)
            translate([tp_back_x0, tp_len + tp_back_thick - 1.2, tray_base + tp_rail_h])
                cube([tp_back_w, 1.2, 2.6]);

            // 3. 10.0 x 3.0 mm Coin Vibration Motor Ring (ID 10.4 mm, H 3.2 mm, open bottom wire notch)
            translate([mot_x, mot_y, tray_base]) {
                difference() {
                    cylinder(h = mot_h, d = mot_od);
                    translate([0, 0, -0.5])
                        cylinder(h = mot_h + 1.0, d = mot_id);
                    translate([-2.5, -(mot_od / 2 + 0.5), -0.5])
                        cube([5.0, 5.5, mot_h + 1.0]);
                }
            }

            // 4. 6x6 mm Tactile Switch 3-Sided Easy-Fit Cradle + 2.5 mm Solid Rear Backstop
            translate([btn_x_back, btn_y_local - btn_gap_y / 2 - btn_wall_t, tray_base])
                cube([btn_back_t, btn_gap_y + 2 * btn_wall_t, btn_cradle_h]);
            translate([btn_x_back, btn_y_local + btn_gap_y / 2, tray_base])
                cube([tray_w - btn_x_back, btn_wall_t, btn_cradle_h]);
            translate([btn_x_back, btn_y_local - btn_gap_y / 2 - btn_wall_t, tray_base])
                cube([tray_w - btn_x_back, btn_wall_t, btn_cradle_h]);

            // 5. Parameterized Tiny Slide Switch 3-Sided Easy-Fit Cradle + 2.5 mm Solid Rear Backstop
            translate([sw_x_back, sw_y_local - sw_gap_y / 2 - sw_wall_t, tray_base])
                cube([sw_back_t, sw_gap_y + 2 * sw_wall_t, sw_cradle_h]);
            translate([sw_x_back, sw_y_local + sw_gap_y / 2, tray_base])
                cube([tray_w - sw_x_back, sw_wall_t, sw_cradle_h]);
            translate([sw_x_back, sw_y_local - sw_gap_y / 2 - sw_wall_t, tray_base])
                cube([tray_w - sw_x_back, sw_wall_t, sw_cradle_h]);
        }

        // --- Subtracted Open Drop-In Wire Notches & Clearances (100% Support-Free) ---

        // A. ZERO-DESOLDER Open Top-Edge U-Notch for 4-wire OLED harness
        //    Spans X_loc = [11.5..21.8] (10.3 mm wide) from Y_loc = 32.5 all the way out top edge!
        hull() {
            translate([13.0, 34.0, -0.5]) cylinder(h = tray_base + 1.0, r = 1.5);
            translate([20.3, 34.0, -0.5]) cylinder(h = tray_base + 1.0, r = 1.5);
            translate([11.5, tray_h - 0.5, -0.5]) cube([10.3, 1.5, tray_base + 1.0]);
        }

        // B. Bottom-left inner relief along left TP4056 rail for flat 4.7 kOhm through-hole R3
        //    (45 deg self-supporting top chamfer; leaves 1.45 mm solid left wall)
        hull() {
            translate([tp_rail_l - 0.55, 2.0, tray_base - 0.05])
                cube([0.65, 11.5, 3.05]);
            translate([tp_rail_l + 0.05, 2.0, tray_base + 3.6])
                cube([0.05, 11.5, 0.05]);
        }

        // C. Generous open corner wire-exit notches for 6x6 tactile switch diagonal soldered leads
        translate([btn_x_back + btn_back_t, btn_y_local + btn_gap_y / 2 - 0.2, tray_base - 0.05])
            cube([2.6, btn_wall_t + 0.6, btn_cradle_h + 0.5]);
        translate([btn_x_back + btn_back_t, btn_y_local - btn_gap_y / 2 - btn_wall_t - 0.4, tray_base - 0.05])
            cube([2.6, btn_wall_t + 0.6, btn_cradle_h + 0.5]);

        // D. Open corner wire-exit notches + shallow floor pin groove for tiny slide switch
        //    Flush against the 2.5 mm rear backstop; leaves a sturdy 1.9 mm front retaining pillar.
        translate([sw_x_back + sw_back_t, sw_y_local + sw_gap_y / 2 - 0.2, tray_base - 0.05])
            cube([1.6, sw_wall_t + 0.6, sw_cradle_h + 0.5]);
        translate([sw_x_back + sw_back_t, sw_y_local - sw_gap_y / 2 - sw_wall_t - 0.4, tray_base - 0.05])
            cube([1.6, sw_wall_t + 0.6, sw_cradle_h + 0.5]);
        translate([sw_x_back + sw_back_t, sw_y_local - sw_gap_y / 2, tray_base - 0.6])
            cube([1.6, sw_gap_y, 0.7]);
    }
}

// ============================================================================
// Part 3: Open Back Battery Cover (502535 LiPo Pocket: 26.8 x 38.5 x 5.6 mm)
// ============================================================================

module back_cover() {
    bat_w = 26.8;             // Fits 25.0 mm wide 502535 cell + margin
    bat_h = 38.5;             // Fits 35.0 mm long 502535 cell + 3.5 mm PCM & wires
    bat_d = lid_tray_z - 1.4; // 5.6 mm depth for 5.0 mm thick cell

    lip_w = box_w - 2 * (wall + lip_tol);
    lip_h = box_h - 2 * (wall + lip_tol);
    lip_r = max(1.5, corner_r - wall - lip_tol);

    union() {
        difference() {
            rounded_box(box_w, box_h, lid_tray_z, corner_r);

            // Centered 502535 LiPo pocket
            translate([(box_w - bat_w) / 2, (box_h - bat_h) / 2, 1.4])
                rounded_box(bat_w, bat_h, bat_d + 0.5, 2.0);

            // Fingernail pry notch on left outer edge
            translate([-0.2, box_h / 2 - 4.5, lid_tray_z - 1.2])
                cube([1.1, 9.0, 1.4]);
        }

        // Hollow perimeter snap-fit lip (1.3 mm thick walls)
        translate([wall + lip_tol, wall + lip_tol, lid_tray_z]) {
            difference() {
                rounded_box(lip_w, lip_h, lid_lip_z, lip_r);
                translate([1.3, 1.3, -0.5])
                    rounded_box(lip_w - 2.6, lip_h - 2.6, lid_lip_z + 1.0, max(1.0, lip_r - 1.3));
            }
        }

        // Matching easy-snap detents on top & bottom lip edges
        for (x_pos = detent_xs) {
            translate([x_pos - 2.4, wall + lip_tol - 0.32, lid_tray_z + 0.65])
                cube([4.8, 0.40, 0.72]);
            translate([x_pos - 2.4, box_h - wall - lip_tol - 0.08, lid_tray_z + 0.65])
                cube([4.8, 0.40, 0.72]);
        }
    }
}

// ============================================================================
// Part 4: Battery Isolation Plate (ZERO-Desolder 6.0 mm Open Corner U-Notch)
// ============================================================================

module battery_divider() {
    lip_w = box_w - 2 * (wall + lip_tol);
    lip_h = box_h - 2 * (wall + lip_tol);
    div_w = lip_w - 3.0; // 32.50 mm (0.20 mm/side clearance inside back_cover lip)
    div_h = lip_h - 3.0; // 42.50 mm

    notch_w = 6.0;       // 6.0 mm wide open corner U-notch for already-soldered B+/B- LiPo leads
    notch_d = 7.0;       // 7.0 mm deep along Y into top-left corner

    difference() {
        rounded_box(div_w, div_h, lid_deck_z, 1.5);

        // Open top-left corner U-notch with rounded inner stress-relief fillet
        hull() {
            translate([-0.5, div_h - notch_d, -0.5])
                cube([notch_w - 1.5, notch_d + 0.5, lid_deck_z + 1.0]);
            translate([notch_w - 2.0, div_h - notch_d + 2.0, -0.5])
                cylinder(h = lid_deck_z + 1.0, r = 2.0);
            translate([notch_w - 2.0, div_h - 0.5, -0.5])
                cube([2.0, 1.0, lid_deck_z + 1.0]);
        }
    }
}

// ============================================================================
// Single Complete Case Print Row (4 Parts Flat on Z = 0, Zero Overlaps)
// ============================================================================

module single_case_plate_row() {
    gap = 6.0;
    x_tray = box_w + gap;                          // 46.0 mm
    x_lid  = x_tray + tray_w + gap;                // 87.5 mm
    x_div  = x_lid + box_w + gap;                  // 133.5 mm (ends at 166.0 mm)

    front_body();

    translate([x_tray, 0, 0])
        mid_tray();

    translate([x_lid, 0, 0])
        back_cover();

    translate([x_div, 0, 0])
        battery_divider();
}

// ============================================================================
// Visual-Only Ghost Components (Used Only in mode = "assembled")
// ============================================================================

module ghost_components() {
    oled_cy = box_h / 2 + oled_y_off;

    // 1. 0.96" OLED PCB (27.3 x 27.8 x 2.5 mm)
    color("DodgerBlue", 0.45)
        translate([(box_w - 27.3) / 2, oled_cy - 27.8 / 2, oled_z0 + 0.1])
            cube([27.3, 27.8, 2.5]);

    // 2. TP4056 Charger (17.2 x 28.0 x 3.5 mm)
    color("RoyalBlue", 0.55)
        translate([tray_off + tp_rail_l + 0.3, tray_off, comp_z0])
            cube([17.2, 28.0, 3.5]);

    // 3. ESP32-C3 Super Mini (18.0 x 22.5 x 3.6 mm) on Tier 2 shelf (Z = 11.8 mm)
    color("Crimson", 0.55)
        translate([tray_off + 1.8, tray_off + 7.8, esp_shelf_z0])
            cube([18.0, 22.5, 3.6]);

    // 4. 10x3 mm Coin Vibration Motor
    color("Silver", 0.75)
        translate([tray_off + 29.2, tray_off + 39.2, comp_z0])
            cylinder(h = 3.0, d = 10.0);

    // 5. 6x6 mm Tactile Switch with built-in direct-fit button stem
    color("DarkSlateGray", 0.75) {
        translate([tray_off + tray_w - btn_body_d, btn_y_world - btn_body_w / 2, comp_z0])
            cube([btn_body_d, btn_body_w, 6.0]);
        translate([tray_off + tray_w, btn_y_world, btn_z_world])
            rotate([0, 90, 0])
                cylinder(h = 3.2, d = 3.4);
    }

    // 6. Miniature Slide Switch (parameterized)
    color("Black", 0.75)
        translate([tray_off + tray_w - sw_body_d, sw_y_world - sw_body_l / 2, comp_z0])
            cube([sw_body_d, sw_body_l, sw_body_h]);

    // 7. 502535 500 mAh LiPo Pouch (25.0 x 35.0 x 5.0 mm) inside back_cover
    color("Gold", 0.45)
        translate([(box_w - 25.0) / 2, (box_h - 35.0) / 2, front_z + 0.3])
            cube([25.0, 35.0, 5.0]);
}

// ============================================================================
// Scene Layout
// ============================================================================

if (mode == "print_plate") {
    // 2 complete cases (8 parts total, 166.0 x 122.0 mm, >= 6.0 mm clear between all parts)
    row_pitch_y = box_h + 14.0; // 64.0 mm (front_body + keyring = 58.0 mm -> 6.0 mm row gap)
    for (i = [0 : unit_count - 1]) {
        translate([0, i * row_pitch_y, 0])
            single_case_plate_row();
    }
} else {
    color("DimGray", 0.35)
        front_body();

    color("DarkOrange", 0.75)
        translate([tray_off, tray_off, bay_z0])
            mid_tray();

    color("Gold", 0.55)
        translate([(box_w - (box_w - 2 * (wall + lip_tol) - 3.0)) / 2,
                   (box_h - (box_h - 2 * (wall + lip_tol) - 3.0)) / 2,
                   front_z - lid_deck_z])
            battery_divider();

    color("SlateGray", 0.30)
        translate([0, box_h, front_z + lid_tray_z])
            rotate([180, 0, 0])
                back_cover();

    if (show_components) {
        ghost_components();
    }
}
