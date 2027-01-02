// Frame 1 on the nested "widget" sprite. Only the game HUD belongs to _root.
// SkyUI owns the holder's visibility. The native action owns this clip's visibility.
// setEscape receives the native Active operation, not the DD menu index or request ID.
this.ACTION_STRUGGLE = 1;
this.ACTION_CUT = 2;
this.ACTION_PICK = 3;
this.ACTION_REPAIR = 4;
this.ACTION_KEY = 5;
this.STYLE_CLASSIC = 0;
this.STYLE_RAVENS = 1;

this._visible = false;
this.registered = false;
this.style = -1;
this.originX = 0;
this.originY = 0;
this.posX = 50;
this.posY = 76;
this.sizePct = 100;
this.opacity = 92;
// Same centerline as artwork.rim. Gold grows inward, never along the sweep.
this.RING_RADIUS = 96;
this.START_DEGREES = 120;
this.SWEEP_DEGREES = 300;
this.travel = this.RING_RADIUS * this.SWEEP_DEGREES * Math.PI / 180;

function setRootPath(path) { this.rootPath = path; }
function setClientInfo(info) { this.clientInfo = info; }
function setHAnchor(anchor) { this.hAnchor = anchor; }
function setVAnchor(anchor) { this.vAnchor = anchor; }
function setAlpha(alpha) { this._alpha = alpha; }
function setPositionX(x) { this.originX = x; this.layout(); }
function setPositionY(y) { this.originY = y; this.layout(); }
function setHudMetrics(metrics) { this.metrics = metrics; this.layout(); }

function layout() {
    var m = this.metrics;
    if (m == undefined) {
        return;
    }
    // SkyUI locks WidgetContainer to the top-left. Convert its safe offsets
    // back to the full HUD extent before mapping from the 1280 x 720 canvas.
    var w = m.hMax + m.hMin;
    var h = m.vMax + m.vMin;
    // Keep equal travel even if the viewport must limit the common scale.
    var scale = Math.min(h * 0.11 / 200 * this.sizePct / 100, w / 690, h / 264);
    var halfW = 345 * scale;
    var halfH = 69 * scale;
    if (this.style == this.STYLE_RAVENS) {
        halfW = 132 * scale;
        halfH = halfW;
    }
    this._x = -m.hMin + this.originX * w / 1280;
    this._y = -m.vMin + this.originY * h / 720;
    this.face._alpha = this.opacity;
    this.face._x = Math.max(halfW,Math.min(w - halfW,w * this.posX / 100));
    this.face._y = Math.max(halfH,Math.min(h - halfH,h * this.posY / 100));
    this.face._xscale = scale * 100;
    this.face._yscale = scale * 100;
}

function setModes() {
    var hud = _root.HUDMovieBaseInstance;
    var holder = this._parent;
    var i = 0;
    while (i < arguments.length) {
        holder[arguments[i]] = true;
        i = i + 1;
    }
    var modes = hud.HUDModes;
    holder._visible = holder.hasOwnProperty(modes[modes.length - 1]);
    if (!this.registered && hud.HudElements != undefined) {
        hud.HudElements.push(holder);
        this.registered = true;
    }
}

// Flat radial ends keep both caps within the real interval. Each quadratic
// spans at most 15 degrees, with a fixed rotation per step on the unit circle.
function band(clip, a, b, radius, width, color, alpha) {
    var inner = radius - width / 2;
    var outer = radius + width / 2;
    var n = Math.ceil((b - a) * 12 / Math.PI);
    var step = (b - a) / n;
    var c = Math.cos(step);
    var s = Math.sin(step);
    var k = s / (1 + c);
    var x = Math.cos(a);
    var y = Math.sin(a);
    var i = 0;
    var nx;
    var ny;
    if (alpha == undefined) {
        alpha = 100;
    }
    clip.beginFill(color,alpha);
    clip.moveTo(outer * x,outer * y);
    while (i < n) {
        nx = x * c - y * s;
        ny = y * c + x * s;
        clip.curveTo(outer * (x - y * k),outer * (y + x * k),outer * nx,outer * ny);
        x = nx;
        y = ny;
        i = i + 1;
    }
    clip.lineTo(inner * x,inner * y);
    while (i > 0) {
        nx = x * c + y * s;
        ny = y * c - x * s;
        clip.curveTo(inner * (x + y * k),inner * (y - x * k),inner * nx,inner * ny);
        x = nx;
        y = ny;
        i = i - 1;
    }
    clip.lineTo(outer * x,outer * y);
    clip.endFill();
}

// Each layout caches two windows. Only Cut has a dormant window.
// Hidden Pick and Key hide the caps as well as the fill.
function target(plate, style, lo, hi, active) {
    var strip = plate.gold;
    var low = plate.low;
    var high = plate.high;
    if (!active) {
        strip = plate.ghost;
        low = plate.dimLow;
        high = plate.dimHigh;
    }
    if (strip.lo == lo && strip.hi == hi) {
        return;
    }
    if (style == this.STYLE_RAVENS && strip.lo != undefined) {
        strip.clear();
    }
    strip.lo = lo;
    strip.hi = hi;
    strip._visible = lo >= 0 && hi > lo;
    if (style == this.STYLE_CLASSIC) {
        low._visible = strip._visible;
        high._visible = strip._visible;
        if (strip._visible) {
            strip._x = -220 + this.travel * lo;
            strip._xscale = this.travel * (hi - lo);
            low._x = strip._x;
            high._x = -220 + this.travel * hi;
        }
        return;
    }
    if (!strip._visible) {
        return;
    }
    var sweep = this.SWEEP_DEGREES * Math.PI / 180;
    var a = (this.START_DEGREES + this.SWEEP_DEGREES * lo) * Math.PI / 180;
    var b = (this.START_DEGREES + this.SWEEP_DEGREES * hi) * Math.PI / 180;
    if (active) {
        // Leave the outer Cut stroke (inner radius 104.3) clear of both caps.
        var thickness = 16;
        var mid = 102.4 - thickness / 2;
        var endRadius = 94;
        var shadow = Math.min(0.0102 * sweep,(b - a) * 0.23);
        var white = Math.min(0.0065 * sweep,(b - a) * 0.16);
        this.band(strip,a,b,mid,thickness + 3.2,0x0c0c0d,98);
        this.band(strip,a,b,mid,thickness,0xe6aa4e);
        this.band(strip,a,b,99.3,4.9,0xffdc86);
        this.band(strip,a,b,87.8,1.8,0xffe6a9);
        this.band(strip,a,a + shadow,endRadius,20,0x0c0c0d,98);
        this.band(strip,b - shadow,b,endRadius,20,0x0c0c0d,98);
        this.band(strip,a,a + white,endRadius,18.8,0xfff1c8);
        this.band(strip,b - white,b,endRadius,18.8,0xfff1c8);
    } else {
        var cap = Math.min(0.0045 * sweep,(b - a) / 4);
        this.band(strip,a,b,this.RING_RADIUS,13.4,0x0c0c0d);
        this.band(strip,a,b,this.RING_RADIUS,9.4,0xaaa79f);
        this.band(strip,a,b,this.RING_RADIUS,6,0x363437);
        this.band(strip,a,a + cap,this.RING_RADIUS,12,0xaaa79f);
        this.band(strip,b - cap,b,this.RING_RADIUS,12,0xaaa79f);
    }
}

function selectAction(plate, style, action) {
    plate.action = action;
    plate.struggle._visible = action == this.ACTION_STRUGGLE;
    plate.cut._visible = action == this.ACTION_CUT;
    plate.pick._visible = action == this.ACTION_PICK;
    plate.repair._visible = action == this.ACTION_REPAIR;
    plate.key._visible = action == this.ACTION_KEY;
    plate.under._visible = action == this.ACTION_REPAIR;
    if (style == this.STYLE_CLASSIC) {
        plate.trail._visible = action == this.ACTION_STRUGGLE;
        plate.stroke._visible = action == this.ACTION_CUT;
        plate.unlock._visible = action == this.ACTION_KEY;
        plate.gain._visible = false;
        plate.loss._visible = false;
    } else {
        plate.orbit._visible = action == this.ACTION_STRUGGLE;
        plate.progress._visible = action == this.ACTION_CUT || action == this.ACTION_REPAIR ||
            action == this.ACTION_KEY;
    }
}

function fillArc(clip, action, value, inside) {
    if (clip.action == action && clip.fraction == value && clip.inside == inside) {
        return;
    }
    clip.action = action;
    clip.fraction = value;
    clip.inside = inside;
    clip.clear();
    if (value <= 0) {
        return;
    }
    var a = this.START_DEGREES * Math.PI / 180;
    var b = (this.START_DEGREES + this.SWEEP_DEGREES * value) * Math.PI / 180;
    if (action == this.ACTION_CUT) {
        this.band(clip,a,b,106,6.8,0x0c0c0d);
        this.band(clip,a,b,106,3.4,0xfff8eb);
    } else if (action == this.ACTION_REPAIR) {
        var ink = 0xec9e76;
        if (inside) {
            ink = 0x91dbc6;
        }
        this.band(clip,a,b,125,8,0x0c0c0d);
        this.band(clip,a,b,125,5.3,ink);
    } else {
        this.band(clip,a,b,106,10,0x0c0c0d);
        this.band(clip,a,b,106,6.8,0xe4a857);
        this.band(clip,a,b,107.7,3.2,0xffe6a6);
    }
}

// One native sample per call. No clock, input, easing or independent hit logic.
function setEscape(style, visible, p, dir, lo, hi, action, lo2, hi2, repair, x, y, scale, opacity) {
    if (!visible || !this.registered || !this._parent._visible ||
        !this._parent._parent._visible || !this._alpha ||
        this.metrics == undefined || this.metrics.hMax == undefined) {
        this._visible = false;
        return false;
    }
    if (action == undefined) {
        action = this.ACTION_STRUGGLE;
    }
    if (x == undefined) {
        x = 50;
        y = 76;
        scale = 100;
        opacity = 92;
    }
    var face = this.face;
    var plate = face.classic;
    if (style == this.STYLE_RAVENS) {
        plate = face.ravens;
    }
    if (this.style != style || this.posX != x || this.posY != y ||
        this.sizePct != scale || this.opacity != opacity) {
        face.classic._visible = style == this.STYLE_CLASSIC;
        face.ravens._visible = style == this.STYLE_RAVENS;
        this.style = style;
        this.posX = x;
        this.posY = y;
        this.sizePct = scale;
        this.opacity = opacity;
        this.layout();
    }
    if (!face._xscale || !face._yscale || !face._alpha || !plate._visible || !plate.head) {
        this._visible = false;
        return false;
    }
    if (plate.action != action) {
        this.selectAction(plate,style,action);
    }
    if (action == this.ACTION_CUT && dir < 0) {
        this.target(plate,style,lo2,hi2,true);
        this.target(plate,style,lo,hi,false);
    } else {
        if (action == this.ACTION_KEY) {
            lo = -1;
            hi = -1;
        }
        this.target(plate,style,lo,hi,true);
        if (action == this.ACTION_CUT) {
            this.target(plate,style,lo2,hi2,false);
        } else {
            this.target(plate,style,-1,-1,false);
        }
    }
    var inside = action == this.ACTION_REPAIR && p >= lo && p <= hi;
    plate.head.plain._visible = !inside;
    plate.head.warm._visible = inside;
    if (style == this.STYLE_CLASSIC) {
        plate.head._x = -220 + this.travel * p;
    } else {
        plate.head._rotation = this.START_DEGREES + this.SWEEP_DEGREES * p;
    }
    if (action == this.ACTION_STRUGGLE) {
        var tail = Math.min(1,p / 0.06);
        if (dir < 0) {
            tail = -Math.min(1,(1 - p) / 0.06);
        }
        if (style == this.STYLE_CLASSIC) {
            plate.trail._x = plate.head._x;
            plate.trail._xscale = tail * 100;
        } else {
            plate.orbit._rotation = plate.head._rotation;
            plate.orbit.trail._yscale = tail * 100;
        }
    } else if (action != this.ACTION_PICK) {
        if (style == this.STYLE_CLASSIC) {
            if (action == this.ACTION_CUT) {
                plate.stroke._xscale = this.travel * p;
            } else if (action == this.ACTION_REPAIR) {
                plate.gain._visible = inside;
                plate.loss._visible = !inside;
                plate.gain._xscale = this.travel * repair;
                plate.loss._xscale = this.travel * repair;
            } else {
                plate.unlock._xscale = this.travel * p;
            }
        } else {
            var value = p;
            if (action == this.ACTION_REPAIR) {
                value = repair;
            }
            this.fillArc(plate.progress,action,value,inside);
        }
    }
    this._visible = true;
    return true;
}
