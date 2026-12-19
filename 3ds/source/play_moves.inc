// The eight additional move families share the bounded field pool.
static bool modernCast(int b) {
    MoveInst& m = gMoves[b]; const MoveDef& d = MOVES[m.id]; const float* v = m.v;
    float ca = cosf(P.aim), sa = sinf(P.aim), radius = fmaxf(20, v[K_RADIUS]);
    float dmg = v[K_DMG] * atkBase(d);
    if(v[K_LOWHP]>0)dmg *= 1 + (v[K_LOWHP]-1) * (1 - P.hp / fmaxf(1, P.maxHp));
    if (v[K_FULLHP] > 0) dmg *= v[K_FULLHP]+(1-v[K_FULLHP])*P.hp/fmaxf(1,P.maxHp); u32 color = TYPE_RGB[d.type];
    if (d.kind == MK_HITRUN) {
        fxArc(P.x, P.y - 8, radius, P.aim, 2.4f, color, 0.25f);
        for (int i = 0; i < MAXE; i++) {
            Enemy& e = gE[i]; if (!e.on) continue;
            float dx = e.x - P.x, dy = e.y - P.y;
            if (dx * ca + dy * sa >= -e.r && distf(e.x, e.y, P.x, P.y) <= radius + e.r)
                hitMove(e, dmg, d.type, d.cat, v, dx, dy, m.id);
        }
        float length = fmaxf(36, v[K_RANGE]);
        for (float dd = 4; dd <= length; dd += 4) {
            float nx = P.x - ca * 4, ny = P.y - sa * 4, px = nx, py = ny;
            pushOut(px, py, 7);
            if (fabsf(px - nx) + fabsf(py - ny) > 1) break;
            P.x = nx; P.y = ny;
        }
        P.invuln = fmaxf(P.invuln, 0.3f); sfxPlay(SFX_HIT); return true;
    }
    float x = P.x, y = P.y;
    if (d.kind == MK_GEYSER || d.kind == MK_HAMMER || d.kind == MK_MARK) {
        if (gTarget < 0 || !gE[gTarget].on) return false;
        x = gE[gTarget].x; y = gE[gTarget].y;
    }
    Field* f = newField(FD_MODERN, m, x, y); if (!f) return false;
    f->dmg = dmg; f->r = radius; f->ca = ca; f->sa = sa; f->a = 0;
    if (d.kind == MK_COUNTER) f->life = v[K_DUR] > 0 ? v[K_DUR] : 1;
    else if (d.kind == MK_DIVE) {
        f->life = v[K_DUR] > 0 ? v[K_DUR] : 0.7f;
        P.invuln = fmaxf(P.invuln, f->life + 0.1f);
    } else if (d.kind == MK_HAMMER) {
        f->life = v[K_CHARGE] > 0 ? v[K_CHARGE] : 0.8f;
    } else f->life = v[K_DUR] > 0 ? v[K_DUR] : 4;
    if (d.kind == MK_MARK) { f->i = gE[gTarget].id; f->life = v[K_DUR]; }
    f->next = d.kind == MK_GEYSER ? 0.35f : 0;
    fxRing(x, y, 4, radius, color, 0.35f, 2); sfxPlay(SFX_SHOOT); return true;
}
static void modernFieldStep(Field& f, float dt) {
    const MoveDef& d = MOVES[f.mid]; u32 color = TYPE_RGB[f.type];
    if (d.kind == MK_COUNTER || d.kind == MK_DIVE) { f.x = P.x; f.y = P.y; }
    if (d.kind == MK_MARK) {
        for (int i = 0; i < MAXE; i++) if (gE[i].on && gE[i].id == f.i) { f.x = gE[i].x; f.y = gE[i].y; break; }
    }
    bool persistent = d.kind == MK_MARK || d.kind == MK_FIELD || d.kind == MK_GEYSER || d.kind == MK_TERRAIN;
    if (!persistent && f.t >= f.life) {
        float k = d.kind == MK_COUNTER ? fminf(fmaxf(1, f.v[K_MAX]), 1 + f.a / fmaxf(1, P.maxHp * 0.15f)) : 1;
        blastAt(f, f.r, k); breakProps(f.x, f.y, f.r, f.dmg * k);
        fxRing(f.x, f.y, 5, f.r, color, 0.4f, 5); fxBurst(f.x, f.y - 8, color, 10, 140);
        f.on = false; return;
    }
    if (!persistent) return;
    if (f.t >= f.life) { f.on = false; return; }
    f.next -= dt;
    if (f.next > 0) return;
    f.next += f.v[K_RATE] > 0 ? f.v[K_RATE] : 0.5f;
    if (d.kind == MK_MARK) {
        for (int i = 0; i < MAXE; i++) if (gE[i].on && gE[i].id == f.i) gE[i].shredT = fmaxf(gE[i].shredT, 0.7f);
    }
    if (f.dmg > 0) blastAt(f, f.r, 1);
    if ((d.kind == MK_FIELD || d.kind == MK_TERRAIN) && distf(P.x, P.y, f.x, f.y) <= f.r && f.v[K_SELFAMOUNT] > 0) {
        int stat = (int)f.v[K_SELFSTAT];
        if (stat == 5) healPlayer(f.v[K_SELFAMOUNT] * 0.5f);
        else if (stat >= 0 && stat < 6) { P.gainAmt[stat] = fmaxf(P.gainAmt[stat], f.v[K_SELFAMOUNT]); P.gainT[stat] = fmaxf(P.gainT[stat], 0.6f); }
    }
    for (int i = 0; i < MAXE; i++) if (gE[i].on && distf(gE[i].x, gE[i].y, f.x, f.y) <= f.r + gE[i].r && f.v[K_SLOW] > 0) {
        gE[i].slow = fmaxf(gE[i].slow, f.v[K_SLOW]); gE[i].slowT = fmaxf(gE[i].slowT, 0.7f);
    }
}
