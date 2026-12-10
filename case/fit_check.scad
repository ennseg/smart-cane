// Быстрый образец: окно и направляющие GY-530, выключатель и гладкий штифт.
// Печатать в заданном положении. Размеры наследуются из основной модели корпуса.
include <body.scad>

module fit_check() {
    // В локальных координатах Y=0 — наружная плоскость, как на каждой грани корпуса.
    left=-max(b_sensor_port[0]/2+7,b_sensor_pcb[0]/2+8);
    aux=max(b_sensor_port[0]/2,b_sensor_pcb[0]/2)+10;
    end=aux+b_switch_cut[0]/2+4;
    zmin=min(-b_sensor_chip_dz-b_sensor_pcb[1]/2-4,-b_sensor_port[1]/2-4);
    zmax=max(-b_sensor_chip_dz+b_sensor_pcb[1]/2+9,b_sensor_port[1]/2+6);
    rotate([-90,0,0]) difference() {
        union() {
            translate([left,-b_wall,zmin]) cube([end-left,b_wall,zmax-zmin]);
            b_sensor_guides();
        }
        b_sensor_cuts();
        translate([aux-b_switch_cut[0]/2,-b_wall-1,-4-b_switch_cut[1]/2])
            cube([b_switch_cut[0],b_wall+2,b_switch_cut[1]]);
        translate([aux,1,8]) rotate([90,0,0])
            cylinder(h=b_wall+2,d=b_pin_bore_d,$fn=48);
    }
}

fit_check();
