// polar_decomp (Core/game/maths/src/vecmat.c, 1140 bytes): 4 of 285 instructions differ, only by the division
//
// OPEN: only the division. The original has `div.s`, then the jump, and a `nop` in the slot behind the jump; ours has the jump first and the
// `div.s` in its slot. The source is taken for right: NOTES.md, "The division".
/*
================
polar_decomp

M = Q S: Q turns, or turns and mirrors, and S is symmetric. Higham's method, which comes nearer to Q in each step. Returns the sign of M's
determinant
================
*/
float polar_decomp(float (*M)[4], float (*Q)[4], float (*S)[4])
{
    HMatrix Mk, MadjTk, Ek;
    f32 det, M_one, M_inf, MadjT_one, MadjT_inf, E_one, gamma, g1, g2;    // named as in Graphics Gems IV
    int i, j;

    {
        int i, j;

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                Mk[i][j] = M[j][i];
            }
        }
    }
    M_one = norm_one(Mk);
    M_inf = norm_inf(Mk);
    do {
        adjoint_transpose(Mk, MadjTk);
        det = vdot(Mk[0], MadjTk[0]);
        if (det == 0.0) {
            do_rank2(Mk, MadjTk, Mk);
            break;
        }

        MadjT_one = norm_one(MadjTk);
        MadjT_inf = norm_inf(MadjTk);
        gamma = sqrt(sqrt((MadjT_one * MadjT_inf) / (M_one * M_inf)) / fabs(det));
        g1 = gamma * 0.5;
        g2 = 0.5 / (gamma * det);

        {
            int i, j;

            for (i = 0; i < 3; i++) {
                for (j = 0; j < 3; j++) {
                    Ek[i][j] = Mk[i][j];
                }
            }
        }
        {
            int i, j;

            for (i = 0; i < 3; i++) {
                for (j = 0; j < 3; j++) {
                    Mk[i][j] = g1 * Mk[i][j] + g2 * MadjTk[i][j];
                }
            }
        }
        {
            int i, j;

            for (i = 0; i < 3; i++) {
                for (j = 0; j < 3; j++) {
                    Ek[i][j] -= Mk[i][j];
                }
            }
        }
        E_one = norm_one(Ek);
        M_one = norm_one(Mk);
        M_inf = norm_inf(Mk);
    } while (E_one > (M_one * 1.0e-6));

    {
        int i, j;

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                Q[i][j] = Mk[j][i];
            }
        }
    }
    Q[W][X] = Q[X][W] = Q[W][Y] = Q[Y][W] = Q[W][Z] = Q[Z][W] = 0;
    Q[W][W] = 1;

    mat_mult(Mk, M, S);
    S[W][X] = S[X][W] = S[W][Y] = S[Y][W] = S[W][Z] = S[Z][W] = 0;
    S[W][W] = 1;

    // away with the rounding errors that make S unsymmetric
    for (i = 0; i < 3; i++) {
        for (j = i; j < 3; j++) {
            S[i][j] = S[j][i] = 0.5 * (S[i][j] + S[j][i]);
        }
    }
    return det;
}
