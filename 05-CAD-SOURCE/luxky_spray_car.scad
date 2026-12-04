// ============================================================
// LUXKY RC Spray Car — CAD parametrik (OpenSCAD)
// ------------------------------------------------------------
// SEMUA UKURAN DI BAWAH = ESTIMASI.
// Ganti setelah mobil diukur. Jangan potong besi dari file ini
// sebelum parameter aktual diisi.
//
// Cara pakai:
//   1. Buka di OpenSCAD (PC).
//   2. Ubah blok PARAMETER.
//   3. F6 render.
//   4. Export STL / PNG.
//   5. Ganti PART untuk melihat potongan tertentu.
// ============================================================

/* [PARAMETER MOBIL — ESTIMASI] */
car_len        = 1150;  // panjang mobil (mm)
car_w          = 680;   // lebar mobil (mm)
chassis_top_z  = 250;   // tinggi atas chassis dari tanah (mm)

/* [PARAMETER RANGKA] */
frame_w        = 420;   // lebar rangka (mm)
frame_len      = 520;   // panjang rangka (mm)
tube           = 20;    // hollow 20x20 (mm)
tube_wall      = 1.2;   // tebal dinding (mm)
plate_t        = 3;     // plat dudukan (mm)

/* [PARAMETER TOWER] */
tower_h        = 1600;  // tinggi total tower (mm)
travel         = 1200;  // langkah naik-turun nozzle (mm)
pillar_gap     = 90;    // jarak pusat 2 pilar (mm)
pillar_w       = 40;    // lebar pilar (mm)
rail_w         = 12;    // MGN12 (mm)

/* [PARAMETER TANGKI & POMPA] */
tank_l         = 200;   // mm (sumbu X)
tank_w         = 150;   // mm (sumbu Y)
tank_h         = 200;   // mm (sumbu Z)
tank_x         = 0;
tank_y         = 90;    // geser ke depan sedikit
pump_d         = 90;    // diameter pompa (mm)

/* [PARAMETER NOZZLE] */
carriage_w     = 110;
carriage_d     = 70;
carriage_h     = 45;
nozzle_len     = 70;

/* [TAMPILAN] */
PART           = "assembly"; // [assembly, exploded, frame, tower, tank, carriage]
explode        = 80;         // jarak exploded view (mm)
show_chain     = true;
show_dims      = false;

$fn = 32;

// ============================================================
// MODUL DASAR
// ============================================================
module hollow_tube(len, axis="y") {
    // hollow persegi tube x tube, panjang len, sumbu axis
    difference() {
        cube([tube, tube, len], center=true);
        cube([tube - 2*tube_wall, tube - 2*tube_wall, len + 0.2], center=true);
    }
}

module tube_x(len) { rotate([0, 90, 0]) hollow_tube(len, "x"); }
module tube_y(len) { rotate([90, 0, 0]) hollow_tube(len, "y"); }
module tube_z(len) { hollow_tube(len, "z"); }

// ============================================================
// RANGKA
// ============================================================
module frame() {
    rail_x = frame_w/2 - tube/2;

    // 2 rail memanjang (Y)
    translate([-rail_x, 0, 0]) rotate([90,0,0]) tube_y(frame_len);
    translate([ rail_x, 0, 0]) rotate([90,0,0]) tube_y(frame_len);

    // cross member (X)
    for (y = [-frame_len/2 + tube/2,
              -frame_len/6,
               frame_len/6,
               frame_len/2 - tube/2]) {
        translate([0, y, 0]) rotate([0,90,0]) tube_x(frame_w);
    }

    // plat dudukan tangki
    translate([0, tank_y, tube/2])
        cube([tank_l + 40, tank_w + 40, plate_t], center=true);

    // plat dudukan pompa
    translate([frame_w/2 - 90, -frame_len/2 + 90, tube/2])
        cube([120, 120, plate_t], center=true);

    // bracket ke chassis (4 titik)
    for (x = [-rail_x, rail_x], y = [-frame_len/2 + 60, frame_len/2 - 60])
        translate([x, y, -tube/2 - 10])
            cube([50, 40, 20], center=true);
}

// ============================================================
// TANGKI 5 L
// ============================================================
module tank() {
    translate([tank_x, tank_y, tank_h/2 + tube/2 + plate_t])
        difference() {
            cube([tank_l, tank_w, tank_h], center=true);
            translate([0, 0, tank_h/2])
                cylinder(d=40, h=10, center=true); // tutup
        }
}

// ============================================================
// POMPA
// ============================================================
module pump() {
    translate([frame_w/2 - 90, -frame_len/2 + 90,
               tube/2 + plate_t + pump_d/2])
        rotate([0, 90, 0])
            cylinder(d=pump_d, h=110, center=true);
}

// ============================================================
// TOWER 2 PILAR + RANTAI
// ============================================================
module sprocket(z) {
    translate([0, 0, z]) rotate([90, 0, 0])
        difference() {
            cylinder(d=60, h=8, center=true);
            cylinder(d=20, h=10, center=true);
            for (a = [0:45:315])
                rotate([0, 0, a])
                    translate([22, 0, 0])
                        cylinder(d=8, h=10, center=true);
        }
}

module chain_loop() {
    if (show_chain) {
        // dua sisi rantai vertikal
        for (x = [-18, 18]) {
            translate([x, 0, (tower_h - 100)/2 + 50])
                cube([6, 10, tower_h - 100], center=true);
        }
        // sprocket bawah & atas
        translate([0, 0, 50]) sprocket(0);
        translate([0, 0, tower_h - 50]) sprocket(0);
    }
}

module pillar(z0, z1) {
    translate([0, 0, (z0 + z1)/2])
        cube([pillar_w, pillar_w, z1 - z0], center=true);
}

module tower() {
    x_fixed  =  pillar_gap/2;
    x_moving = -pillar_gap/2;

    // Pilar 2 (tetap) + guide
    translate([x_fixed, 0, tower_h/2]) pillar(0, tower_h);
    for (y = [-rail_w/2, rail_w/2])
        translate([x_fixed, y, tower_h/2])
            cube([rail_w, rail_w, tower_h], center=true);

    // Pilar 1 (bergerak) — posisi tengah untuk tampilan
    translate([x_moving, 0, 0])
        translate([0, 0, tower_h/2 - travel/2 + travel/2])
            pillar(tower_h/2 - travel/2, tower_h/2 + travel/2);

    // carriage + nozzle di Pilar 1
    translate([x_moving, 0, tower_h/2]) carriage();

    // stepper NEMA23 di bawah
    translate([x_fixed, 0, 60])
        cylinder(d=57, h=56, center=true);

    chain_loop();

    // base plate tower
    translate([0, 0, tube/2 + plate_t])
        cube([pillar_gap + 140, 140, plate_t], center=true);

    // diagonal brace
    for (s = [-1, 1])
        translate([s*(pillar_gap/2 + 55), 0, tower_h*0.35])
            rotate([0, s*12, 0])
                cube([8, 8, tower_h*0.6], center=true);
}

// ============================================================
// CARRIAGE + NOZZLE
// ============================================================
module carriage() {
    difference() {
        cube([carriage_w, carriage_d, carriage_h], center=true);
        // lubang guide
        for (y = [-rail_w/2, rail_w/2])
            translate([0, y, 0])
                cube([rail_w + 1, rail_w + 1, carriage_h + 2], center=true);
    }
    // nozzle menghadap +Y
    translate([0, carriage_d/2 + nozzle_len/2, 0])
        rotate([90, 0, 0])
            cylinder(d=16, h=nozzle_len, center=true);
    // sensor jarak
    translate([0, carriage_d/2 + 15, carriage_h/2 + 8])
        cube([35, 20, 15], center=true);
}

// ============================================================
// ASSEMBLY
// ============================================================
module assembly(ex = 0) {
    translate([0, 0, chassis_top_z]) {
        frame();
        translate([0, 0, ex*0.2]) tank();
        translate([0, 0, ex*0.3]) pump();
        translate([0, -frame_len/2 + 70, tube + plate_t + ex])
            tower();
    }
}

// ============================================================
// RENDER
// ============================================================
if (PART == "assembly") {
    assembly(0);
} else if (PART == "exploded") {
    assembly(explode);
} else if (PART == "frame") {
    frame();
} else if (PART == "tower") {
    tower();
} else if (PART == "tank") {
    tank();
} else if (PART == "carriage") {
    carriage();
}

// dimensi referensi (opsional, untuk cek)
if (show_dims) {
    color("red") translate([0, 0, chassis_top_z + tower_h + 20])
        cube([1, 1, 1]);
}
