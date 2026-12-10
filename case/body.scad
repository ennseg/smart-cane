// Корпус, крышка и рамка батарейного отсека. Все размеры в миллиметрах.
// Оси в сборке: X вдоль четырёх окон, Y вперёд, Z вверх; (0,0,0) — ось шарнира.
// При изменении аппаратуры сначала уточните размеры ниже и проверьте сборку.
b_board_small = [70,30,15];       // длина текстолита, ширина текстолита, толщина с монтажом
b_board_large = [70,60,60];
b_board_gap = 10;
b_margin = 10;                    // запас у краёв плат и для разводки
b_board_substrate = 1.6;          // толщина текстолита
b_board_solder = 2.5;             // место для пайки за текстолитом внутри габарита
b_board_rail_gap = 0.35;          // зазор на одну сторону текстолита
b_board_free_edge = 2;            // чистая полоса по бокам для направляющих
b_wall = 2.8;
b_floor = 3;
b_lid_h = 3;
b_bottom = -62;
b_top = b_bottom+b_floor+2*b_margin+max(b_board_large[0],b_board_small[0])+b_lid_h;
b_back = 14;
b_half = (b_board_small[1]+b_board_large[1]+b_board_gap)/2 + b_margin + 3;
b_half_segment = b_half/2;
b_yaw_inner = 10;
b_yaw_outer = 30;
b_battery = [76,21,18];          // длина вдоль Z, ширина вдоль Y, глубина вдоль X
b_battery_gap = 0.45;            // зазор на сторону в плоскости окна
b_battery_z = (b_top+b_bottom)/2;
b_switch_cut = [10.3,5.3];       // пример под номинальное окно 10 x 5
b_sensor_pcb = [11.5,25,1.6];    // ширина X, длина Z, толщина текстолита; уточнить
b_sensor_gap = 0.4;              // зазор с одной стороны платы
b_sensor_port = [15,16];
b_sensor_z = (b_bottom+b_top)/2-4;
b_sensor_chip_dz = 3;             // оптический центр выше середины платы на эту величину
b_pin_bore_d = 3.4;
b_selftap = 2.6;                 // пробное отверстие под винт M3, проверить купоном
b_eps = 0.04;

function b_setback(x) = min(abs(x),b_half_segment)*tan(b_yaw_inner)
    + max(abs(x)-b_half_segment,0)*tan(b_yaw_outer);
function b_front(x) = b_nose-b_setback(x);
function b_sensor_x(i) = (i-1.5)*b_half_segment;
function b_sensor_a(i) = [-b_yaw_outer,-b_yaw_inner,b_yaw_inner,b_yaw_outer][i];
function b_pcb_dim(i) = i==0 ? b_board_small : b_board_large;
function b_pcb_x(i) = i==0 ? -(b_board_gap+b_board_large[1])/2 :
                              (b_board_gap+b_board_small[1])/2;
function b_pcb_y(i) = b_back+b_wall+(i==0 ? max(24,b_margin) : b_margin);
function b_rail_y(i) = b_pcb_y(i)+b_board_solder;
function b_floor_z() = b_bottom+b_floor;
function b_pcb_z() = b_floor_z()+b_margin;
function b_bat_y() = b_pcb_y(0)+b_board_small[2]+b_margin+2+b_battery_gap+b_battery[1]/2;
// Микрозазор исключает касание поверхностей кармана и стойки крышки по ребру.
b_nose = 0.025 + max(
    b_pcb_y(1)+b_board_large[2]+b_setback(b_pcb_x(1)+b_board_large[1]/2)+b_margin+7.5,
    b_bat_y()+b_battery[1]/2+4.5+4.25+b_setback(b_half)+1);
function b_bat_bolts() = [
    [b_bat_y()-b_battery[1]/2-4.5, b_battery_z+b_battery[0]*0.34],
    [b_bat_y()+b_battery[1]/2+4.5, b_battery_z-b_battery[0]*0.34]
];

module b_outline() {
    polygon([[-b_half,b_back],[b_half,b_back],[b_half,b_front(b_half)],
        [b_half_segment,b_front(b_half_segment)],[0,b_front(0)],
        [-b_half_segment,b_front(b_half_segment)],[-b_half,b_front(b_half)]]);
}
module b_x_cyl(x,y,z,d,l,fn=48) {
    translate([x,y,z]) rotate([0,90,0]) cylinder(d=d,h=l,$fn=fn);
}
module b_at_sensor(i) {
    x=b_sensor_x(i);
    translate([x,b_front(x),b_sensor_z]) rotate([0,0,-b_sensor_a(i)]) children();
}
module b_screw_places() {
    for (s=[-1,1],y=[b_back+8,b_front(b_half)-8])
        translate([s*(b_half-5.5),y,0]) children();
}

// Удерживаем только боковые кромки текстолита; объём компонентов обращён к фасаду.
// Каждая пара направляющих образует паз с нижним упором, открытый сверху.
module b_board_support(i) {
    d=b_pcb_dim(i);
    y=b_rail_y(i);
    z=b_floor_z()-b_eps;
    height=b_pcb_z()+d[0]-3-z;
    for(s=[-1,1]) {
        edge=b_pcb_x(i)+s*d[1]/2;
        // Локальная +X направлена от платы. Полки заходят на край на 1,2 мм.
        translate([edge,0,0]) scale([s,1,1]) {
            translate([b_board_rail_gap,y-2.35,z]) cube([2.5,b_board_substrate+4.7,height]);
            for(ry=[y-b_board_rail_gap-2,y+b_board_substrate+b_board_rail_gap])
                translate([-1.2,ry,z]) cube([1.55+b_board_rail_gap,2,height]);
            translate([-1.2,y-2.35,z])
                cube([4.05,b_board_substrate+4.7,b_pcb_z()-z]);
            // Расширение основания уменьшает изгиб высоких направляющих.
            hull() {
                translate([b_board_rail_gap,y-4.4,z]) cube([3.2,b_board_substrate+8.8,1]);
                translate([b_board_rail_gap,y-2.35,z+13]) cube([2.5,b_board_substrate+4.7,1]);
            }
        }
    }
}
module b_board_top_stops(i) {
    d=b_pcb_dim(i);
    stop_z=b_pcb_z()+d[0]+0.7;
    for(s=[-1,1]) {
        edge=b_pcb_x(i)+s*d[1]/2;
        translate([edge,0,0]) scale([s,1,1])
            translate([-1.25,b_rail_y(i)-0.7,stop_z])
                cube([4,b_board_substrate+1.4,b_top-b_lid_h-stop_z+b_eps]);
    }
}

// Оба боковых паза охватывают кромки модуля. Плата задвигается сверху при снятой крышке.
module b_sensor_guides() {
    a = b_sensor_pcb[0]/2+b_sensor_gap;
    h = b_sensor_pcb[1]+6;
    z0 = -b_sensor_chip_dz-b_sensor_pcb[1]/2;
    face = -b_wall-1.6;
    back = face-b_sensor_pcb[2]-0.45;
    // Рамка вокруг окна несёт направляющие, даже если плата уже самого окна.
    for (s=[-1,1]) {
        translate([s*(a+1)-1,back-1.4,z0-2])
            cube([2,-b_wall+0.75-(back-1.4),h+2]);
        translate([s*(a+0.4)-1.4,back-1.4,z0-2]) cube([2.8,1.4,h+2]);
        // Передние опорные полки только над и под оптическим отверстием.
        for (z=[z0-2,b_sensor_port[1]/2+0.3])
            translate([s*(a+0.4)-1.4,face,z]) cube([2.8,-b_wall+0.75-face,3.2]);
    }
    translate([-a-1.9,back-1.4,z0-2])
        cube([2*a+3.8,-b_wall+0.75-(back-1.4),2]);
}
module b_sensor_cuts() {
    // Только сквозное окно в стенке, не вырезать тыльные направляющие.
    translate([-b_sensor_port[0]/2,-b_wall-.12,-b_sensor_port[1]/2])
        cube([b_sensor_port[0],b_wall+1,b_sensor_port[1]]);
    for (s=[-1,1])
        translate([s*(b_sensor_pcb[0]/2+5)-1.1,-b_wall-1,
                   -b_sensor_chip_dz-b_sensor_pcb[1]/2+1.5])
            cube([2.2,b_wall+3,3.8]);
}

module b_antenna_shelf() {
    // Поверхность 20 x 20 за малой платой. Плата выдвигается вверх независимо от полки.
    x=b_pcb_x(0);
    y=b_back+b_wall-b_eps;
    z=b_top-14;
    difference() {
        union() {
            translate([x-10,y,z]) cube([20,20,2]);
            for (dx=[-9,7]) hull() {
                translate([x+dx,y,z-8]) cube([2,1,9]);
                translate([x+dx,y+12,z]) cube([2,1,1]);
            }
        }
        for (dx=[-6.5,6.5]) translate([x+dx-1,y+8,z-.5]) cube([2,4,3.5]);
    }
}

module b_hinge() {
    // Два ушка по краям, между ними входит ушко хомута шириной 12 мм.
    for (x=[-13,6.45]) hull() {
        b_x_cyl(x,0,0,13,6.55);
        translate([x,b_back-0.1,-11]) cube([6.55,b_wall+0.1,16]);
    }
    // Подвижный индексный рычаг для положений 0, 22.5 и 45 градусов.
    hull() {
        b_x_cyl(6.45,0,0,13,6.55);
        b_x_cyl(6.45,-18,0,9.8,6.55);
    }
}
module b_hinge_cuts() {
    b_x_cyl(-14,0,0,b_pin_bore_d,28);
    b_x_cyl(6.1,-18,0,3.5,7.4);
    b_x_cyl(6.4,-18,0,5.85/cos(30),2.60,6);
}

module b_bat_box() {
    y = b_bat_y()-b_battery[1]/2-b_battery_gap;
    z = b_battery_z-b_battery[0]/2-b_battery_gap;
    l=b_battery[1]+2*b_battery_gap; h=b_battery[0]+2*b_battery_gap;
    depth=b_battery[2]+0.65;
    // Карман закрыт внутрь основного корпуса, провода выходят через его заднюю стенку.
    translate([-b_half,y-2,z-2]) cube([depth+2.2,l+4,h+4]);
    for (p=b_bat_bolts()) b_x_cyl(-b_half,p[0],p[1],8.4,9);
}
module b_bat_cuts() {
    y = b_bat_y()-b_battery[1]/2-b_battery_gap;
    z = b_battery_z-b_battery[0]/2-b_battery_gap;
    l=b_battery[1]+2*b_battery_gap; h=b_battery[0]+2*b_battery_gap;
    depth=b_battery[2]+0.65;
    translate([-b_half-1,y,z]) cube([depth+1,l,h]);
    for (zp=[z+4,z+h-12])
        translate([-b_half+depth-.2,b_bat_y()-3,zp]) cube([4,6,8]);
    for (p=b_bat_bolts()) b_x_cyl(-b_half-1,p[0],p[1],b_selftap,9.5);
}
module battery_bezel() {
    // Съёмная рамка прикрывает край держателя; два M3 x 8/10 входят слева.
    l=b_battery[1]+2*b_battery_gap;
    h=b_battery[0]+2*b_battery_gap;
    y=b_bat_y(); z=b_battery_z;
    difference() {
        union() {
            translate([-b_half-2.4,y-l/2-1.8,z-h/2-1.8]) cube([2.4,l+3.6,h+3.6]);
            for (p=b_bat_bolts()) b_x_cyl(-b_half-2.4,p[0],p[1],8.5,2.4);
        }
        translate([-b_half-3,y-(b_battery[1]-1.2)/2,z-(b_battery[0]-3)/2])
            cube([4,b_battery[1]-1.2,b_battery[0]-3]);
        for (p=b_bat_bolts()) b_x_cyl(-b_half-3,p[0],p[1],3.4,4);
    }
}

module body() {
    rim=b_top-b_lid_h;
    switch_y=b_back+40;
    difference() {
        union() {
            translate([0,0,b_bottom]) linear_extrude(height=rim-b_bottom)
                difference() { b_outline(); offset(delta=-b_wall) b_outline(); }
            translate([0,0,b_bottom]) linear_extrude(height=b_floor) b_outline();
            for(i=[0,1]) b_board_support(i);
            for(i=[0:3]) b_at_sensor(i) b_sensor_guides();
            b_antenna_shelf();
            b_bat_box();
            b_hinge();
            b_screw_places() {
                translate([0,0,rim-11]) cylinder(d=9.4,h=11,$fn=40);
                translate([0,0,rim-14.7]) cylinder(d1=3,d2=9.4,h=3.71,$fn=40);
            }
        }
        for(i=[0:3]) b_at_sensor(i) b_sensor_cuts();
        b_hinge_cuts();
        b_bat_cuts();
        // Четыре гибких провода SOS и мотора, рядом с осью для меньшего хода.
        // Два узких соседних окна позволяют зафиксировать жгут стяжкой изнутри.
        hull() for (xp=[22,27])
            translate([xp,b_back+b_wall+1,0]) rotate([90,0,0])
                cylinder(d=5.5,h=b_wall+2,$fn=32);
        for(xp=[32,38]) translate([xp,b_back-1,-2]) cube([2,b_wall+2,4]);
        translate([b_half-b_wall-1,switch_y-b_switch_cut[0]/2,b_top-8.5-b_switch_cut[1]/2])
            cube([b_wall+2,b_switch_cut[0],b_switch_cut[1]]);
        b_screw_places() translate([0,0,rim-10]) cylinder(d=b_selftap,h=11,$fn=36);
    }
}
module body_cover() {
    rim=b_top-b_lid_h;
    difference() {
        union() {
            translate([0,0,rim]) linear_extrude(height=b_lid_h) b_outline();
            for(i=[0,1]) b_board_top_stops(i);
        }
        b_screw_places() translate([0,0,rim-1]) cylinder(d=3.5,h=b_lid_h+2,$fn=36);
    }
}

// Объёмы компонентов для просмотра компоновки. Они не входят ни в одну печатную деталь.
module body_components() {
    for (i=[0:1]) {
        dims=b_pcb_dim(i);
        color(i==0?"seagreen":"teal",0.68) union() {
            // В габариты включены элементы с обеих сторон, оставлены чистые кромки текстолита.
            translate([b_pcb_x(i)-dims[1]/2,b_rail_y(i),b_pcb_z()])
                cube([dims[1],b_board_substrate,dims[0]]);
            translate([b_pcb_x(i)-dims[1]/2+b_board_free_edge,b_pcb_y(i),b_pcb_z()])
                cube([dims[1]-2*b_board_free_edge,dims[2],dims[0]]);
        }
    }
    color("slategray",0.75)
        translate([-b_half+.3,b_bat_y()-b_battery[1]/2,b_battery_z-b_battery[0]/2])
            cube([b_battery[2],b_battery[1],b_battery[0]]);
    color("wheat",0.9) translate([b_pcb_x(0)-10,b_back+b_wall,b_top-12]) cube([20,20,4]);
    for(i=[0:3]) b_at_sensor(i) {
        color("forestgreen")
            translate([-b_sensor_pcb[0]/2,-b_wall-1.6-b_sensor_pcb[2],
                       -b_sensor_chip_dz-b_sensor_pcb[1]/2])
                cube([b_sensor_pcb[0],b_sensor_pcb[2],b_sensor_pcb[1]]);
        color("black") translate([-2.5,-b_wall-1.6,-1.55]) cube([5,1.45,3.1]);
    }
}
