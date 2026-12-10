// Хомут, шарнир и накладка рукоятки. Все размеры в миллиметрах.
// Начало координат — центр металлической оси; +Z направлен к широкому концу.
grip_narrow_circ = 50;
grip_wide_circ = 70;
grip_taper_length = 207.5;
grip_clamp_station = 30;
// Центр оси шарнира расположен на 45 мм перед осью рукоятки.
// Запас нужен нижней задней кромке корпуса при наклоне к наконечнику.
grip_y = -45;
grip_fit_radial = 0.15;
grip_clamp_height = 17;
grip_split_gap = 1.2;
grip_wall = 4.2;
clamp_bolt_x = 23;
grip_arm_width = 20;
grip_arm_depth = 10;
motor_diameter = 10;
motor_socket_depth = 3.1;
sos_body_width = 6;
sos_body_depth = 3.5;     // Осевой размер корпуса кнопки до основания толкателя
sos_plunger_diameter = 4;
haptic_arm_length = grip_taper_length/2 - grip_clamp_station;

function grip_slope() = (grip_wide_circ-grip_narrow_circ)/(2*PI*grip_taper_length);
function grip_r(z) = grip_narrow_circ/(2*PI)+(grip_clamp_station+z)*grip_slope();
function grip_cover_z() = [15, haptic_arm_length-22];
function grip_cover_x() = grip_arm_width/2-3.1;
function grip_motor_z() = haptic_arm_length-16;

module grip_xcyl(x,y,z,l,d,n=64) {
    translate([x,y,z]) rotate([0,90,0]) cylinder(d=d,h=l,$fn=n);
}
module grip_ycyl(x,y,z,l,d,n=64) {
    translate([x,y,z]) rotate([-90,0,0]) cylinder(d=d,h=l,$fn=n);
}
module grip_cone(h,offset) {
    translate([0,grip_y,-h/2])
        cylinder(h=h,r1=grip_r(-h/2)+offset,r2=grip_r(h/2)+offset,$fn=96);
}

// Две половины расходятся по Y. Небольшой просвет позволяет их стянуть.
module grip_blank(front) {
    height = grip_clamp_height;
    intersection() {
        union() {
            grip_cone(height,grip_fit_radial+grip_wall);
            // Конический корпус и обе площадки под винты образуют одну перемычку.
            hull() {
                for (x = [-clamp_bolt_x,clamp_bolt_x])
                    grip_ycyl(x,grip_y-6.5,0,13,9.6);
            }
        }
        translate([-60, front ? grip_y+grip_split_gap/2 : grip_y-48-grip_split_gap/2,-30])
            cube([120,48,60]);
    }
}
module grip_bolt_cuts() {
    for (x=[-clamp_bolt_x,clamp_bolt_x]) {
        grip_ycyl(x,grip_y-18,0,36,3.5);
        // M3-гайка, 5.5 мм между гранями; открытый карман снаружи наружной половины.
        grip_ycyl(x,grip_y-7,0,3.1,5.8/cos(30),6);
    }
}

// Неподвижный сектор: три сквозных отверстия под отдельный винт M3.
// Ось винта параллельна оси шарнира; гайка находится в подвижном язычке корпуса.
module grip_index_plate() {
    // +Y вперёд, +Z к ладони. Отрицательный поворот вокруг X направлен к наконечнику.
    angles = [0,-22.5,-45];
    radius = 18;
    // Центры упоров отстоят от концов дуги по касательной. Край подвижного
    // язычка имеет радиус 4,9 мм, радиус упора 2,5 мм: остаётся 0,4 мм хода.
    stop_distance = 4.9+2.5+0.4;
    difference() {
        union() {
            hull() {
                grip_xcyl(13.55,grip_y+4.4,0,4.45,7.5);
                grip_xcyl(13.55,-18,0,4.45,9);
            }
            for (i=[0:len(angles)-2]) {
                hull() {
                    for (a=[angles[i],angles[i+1]])
                        grip_xcyl(13.55,-18*cos(a),-18*sin(a),4.45,9);
                }
            }
            // Выступы заходят сбоку на дорожку подвижного язычка и ловят его,
            // даже когда винт фиксации извлечён для перестановки угла.
            for (i=[0,len(angles)-1]) {
                a = angles[i];
                side = i==0 ? -1 : 1;
                y = -radius*cos(a); z = -radius*sin(a);
                sy = y - side*stop_distance*sin(a);
                sz = z + side*stop_distance*cos(a);
                hull() {
                    grip_xcyl(13.55,y,z,4.45,8.5);
                    grip_xcyl(13.55,sy,sz,4.45,5);
                }
                grip_xcyl(9,sy,sz,9,5);
            }
        }
        for (a=angles)
            grip_xcyl(13,-18*cos(a),-18*sin(a),6,3.5);
    }
}
module clamp_front() {
    difference() {
        union() {
            grip_blank(true);
            // Одна центральная проушина внутри двух проушин корпуса.
            hull() {
                grip_xcyl(-6,0,0,12,13);
                grip_xcyl(-6,grip_y+9.3,0,12,16);
            }
            grip_index_plate();
        }
        grip_cone(grip_clamp_height+8,grip_fit_radial);
        grip_bolt_cuts();
        grip_xcyl(-7,0,0,14,3.45);
    }
}

// Местная координата y=0 — сторона накладки рядом с рукояткой;
// y=-10 — сторона у ладони. Наклон следует расширению рукоятки.
module grip_arm_frame() {
    multmatrix([[1,0,0,0],[0,1,-grip_slope(),grip_y-grip_r(0)-0.35],
                [0,0,1,0],[0,0,0,1]]) children();
}
module grip_arm_tray() {
    w = grip_arm_width;
    d = grip_arm_depth;
    l = haptic_arm_length;
    y_inner = -d+2;
    key_w = sos_body_width+0.5;
    difference() {
        union() {
            difference() {
                translate([-w/2,y_inner,0]) cube([w,d-2,l]);
                // Полость открывается после съёма наружной крышки.
                translate([-w/2+1.8,y_inner-0.1,2])
                    cube([w-3.6,d-3.7,l-3.4]);
            }
            // Держатель тактовой кнопки 6×6; под ней опора с прорезью для проводов.
            for (s=[-1,1]) {
                translate([s<0 ? -key_w/2-2.1 : key_w/2,y_inner,l-9])
                    cube([2.1,d-3.1,8]);
                translate([s<0 ? -key_w/2-0.5 : 1.3,y_inner,l-1.5-sos_body_depth-1.5])
                    cube([key_w/2-0.8,d-3.1,1.5]);
            }
            for(x=[-grip_cover_x(),grip_cover_x()],z=grip_cover_z())
                grip_ycyl(x,y_inner,z,d-2.7,4.4);
        }
        translate([0,-d/2,l-2.2])
            cylinder(h=3,d=sos_plunger_diameter+0.5,$fn=48);
        for(x=[-grip_cover_x(),grip_cover_x()],z=grip_cover_z())
            grip_ycyl(x,y_inner-0.2,z,5.5,1.7);
        // Выход провода к корпусу с правого бока выше хомута.
        translate([w/2-2.5,y_inner-0.2,8.5]) cube([4,d-4.2,4]);
    }
}
module clamp_back() {
    difference() {
        union() {
            grip_blank(false);
            grip_arm_frame() grip_arm_tray();
        }
        grip_cone(grip_clamp_height+2,grip_fit_radial);
        grip_bolt_cuts();
    }
}
module arm_cover() {
    w = grip_arm_width;
    d = grip_arm_depth;
    l = haptic_arm_length;
    md = motor_diameter+0.35;
    mz = grip_motor_z();
    grip_arm_frame() difference() {
        union() {
            translate([-w/2,-d,0]) cube([w,2,l]);
            // Буртик внутри гнезда; мотор вкладывается снаружи до упора.
            grip_ycyl(0,-d+1.8,mz,motor_socket_depth-1.8+1.1,md+2.8);
        }
        grip_ycyl(0,-d-0.1,mz,motor_socket_depth+0.1,md);
        grip_ycyl(0,-d-0.2,mz,motor_socket_depth+2,md-2.1);
        translate([-1.3,-d+1.25,mz-md/2-2]) cube([2.6,motor_socket_depth+0.7,3.8]);
        for(x=[-grip_cover_x(),grip_cover_x()],z=grip_cover_z())
            grip_ycyl(x,-d-0.2,z,2.6,2.3);
    }
}
