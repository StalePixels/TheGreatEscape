/* The mask of the original, by the same rule: read the runs until the cell. */
u8 mask_byte(u8 x, u8 y, u8 row)
{
    const u8 *m = block + 0xEC01, *p; u8 v = 0xFF, i, n, list[64][8]; int k, at, h = mask_h ? mask_h - 1 : 0;
    n = 58;
    if (g.room) {
        const u8 *q = block + WORDAT(0x6BAB + 2 * g.room);
        q += 2 + 4 * q[1];
        n = *q++;
        for (i = 0; i < n; ++i) { memcpy(list[i], block + 0xEA7C + 7 * q[i], 7); list[i][7] = 32; }
        m = list[0];
    }
    for (i = 0; i < n; ++i, m += 8) {
        if (x < m[1] || x > m[2] || y < m[3] || y > m[4] || mask_x <= m[5] || mask_y < m[6] || h >= m[7]) continue;
        p = block + WORDAT(0xEBC5 + 2 * m[0]);
        at = (y - m[3]) * p[0] + x - m[1];
        for (++p; ; ) {
            k = *p & 0x80 ? *p++ & 0x7F : 1;
            if (at < k) break;
            at -= k; ++p;
        }
        if (*p) v &= block[0x8218 + 8 * *p + row];
    }
    return v;
}

