// Умная трость. Единицы модели — миллиметры.
// Запустите OpenSCAD и откройте этот файл. F5 — просмотр, F6 — точный расчёт.
// Геометрия корпуса, датчиков и крышки находится в body.scad,
// параметры рукоятки, зажима и канала проводки — в clamp.scad.
include <body.scad>
include <clamp.scad>

/* [Сборка] */
part = "assembly"; // [assembly,body,lid,bezel,clamp_front,clamp_back,arm_cover]
// Положительное значение шкалы означает поворот от нормали К УЗКОМУ концу.
tilt = 0; // [0,22.5,45]
show_lid = true;
show_handle = true;
show_components = false;

module reference_handle() {
    color("#a99882") translate([0,grip_y,-grip_clamp_station])
        cylinder(h=grip_taper_length,r1=grip_narrow_circ/(2*PI),r2=grip_wide_circ/(2*PI),$fn=72);
    color("#a99882") translate([0,grip_y,-grip_clamp_station-56])
        cylinder(h=56,r=grip_narrow_circ/(2*PI),$fn=72);
}

module case_assembly() {
    rotate([-tilt,0,0]) {
        color("#385960") body();
        if (show_lid) color("#91aaa9") body_cover();
        color("#d38554") battery_bezel();
        if (show_components) body_components();
    }
    color("#37564f") clamp_front();
    color("#49746a") clamp_back();
    color("#cf865a") arm_cover();
    if (show_handle) %reference_handle();
}

if (part=="assembly") case_assembly();
else if (part=="body") body();
else if (part=="lid") body_cover();
else if (part=="bezel") battery_bezel();
else if (part=="clamp_front") clamp_front();
else if (part=="clamp_back") clamp_back();
else if (part=="arm_cover") arm_cover();
else if (part=="reference_handle") reference_handle();
else assert(false,str("Неизвестная деталь: ",part));
