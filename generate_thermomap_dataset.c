#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

#define N 64
#define SAMPLES 120
#define TRAIN 96
#define MAX_CHIPS 4

static uint64_t rng_state = UINT64_C(0x544845524d4f4d41);

static uint32_t rand32(void) {
    uint64_t x = rng_state;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    rng_state = x;
    return (uint32_t)((x * UINT64_C(2685821657736338717)) >> 32);
}

static int randint(int lo, int hi) { return lo + (int)(rand32() % (uint32_t)(hi - lo + 1)); }
static double randunit(void) { return (double)rand32() / 4294967295.0; }

typedef struct { int x, y, w, h; double watts; } Chip;

static int overlaps(const Chip *a, const Chip *b) {
    return a->x < b->x + b->w + 2 && a->x + a->w + 2 > b->x &&
           a->y < b->y + b->h + 2 && a->y + a->h + 2 > b->y;
}

static double solve(double *power, double *temp, int *iterations) {
    const double dx = 0.001;                 /* 1 mm grid */
    const double conductivity = 0.35;        /* W/(m K), simplified effective board value */
    const double thickness = 0.0016;         /* m */
    const double h_eff = 20.0;               /* W/(m^2 K), combined convection sink */
    const double g = conductivity * thickness / (dx * dx);
    const double omega = 1.72;
    double next_max = 0.0;
    for (int it = 1; it <= 6000; ++it) {
        double max_change = 0.0;
        for (int color = 0; color < 2; ++color) {
            for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
                if (((x + y) & 1) != color) continue;
                int p = y * N + x;
                double sum = 0.0; int degree = 0;
                if (x > 0)     { sum += temp[p - 1]; degree++; }
                if (x + 1 < N) { sum += temp[p + 1]; degree++; }
                if (y > 0)     { sum += temp[p - N]; degree++; }
                if (y + 1 < N) { sum += temp[p + N]; degree++; }
                double target = (g * sum + power[p] / (dx * dx)) / (degree * g + h_eff);
                double updated = temp[p] + omega * (target - temp[p]);
                double change = fabs(updated - temp[p]);
                temp[p] = updated;
                if (change > max_change) max_change = change;
            }
        }
        if (max_change < 1e-7) { *iterations = it; break; }
        if (it == 6000) *iterations = it;
    }
    next_max = 0.0;
    for (int i = 0; i < N * N; ++i) if (temp[i] > next_max) next_max = temp[i];
    return next_max;
}

static const char *split_name(int i) {
    if (i < TRAIN) return "train";
    if (i < TRAIN + 12) return "validation";
    return "test";
}

static void write_header(FILE *f) {
    fprintf(f, "sample_id");
    for (int i = 0; i < N * N; ++i) fprintf(f, ",c%04d", i);
    fputc('\n', f);
}

static void write_map(FILE *f, int sample, const double *v, int power_map) {
    fprintf(f, "TM%03d", sample + 1);
    for (int i = 0; i < N * N; ++i)
        fprintf(f, power_map ? ",%.7f" : ",%.5f", v[i]);
    fputc('\n', f);
}

static int mkdir_one(const char *path) {
    if (mkdir(path, 0777) == 0 || errno == EEXIST) return 0;
    return -1;
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "thermomap_preliminary_dataset_v0.1";
    if (mkdir_one(out) != 0) { perror("mkdir output"); return 1; }
    char path[1024];
    FILE *power_csv, *temp_csv, *meta;

    snprintf(path, sizeof(path), "%s/power_maps.csv", out);
    power_csv = fopen(path, "w"); if (!power_csv) { perror(path); return 1; }
    snprintf(path, sizeof(path), "%s/temperature_rise_maps.csv", out);
    temp_csv = fopen(path, "w"); if (!temp_csv) { perror(path); return 1; }
    snprintf(path, sizeof(path), "%s/metadata.csv", out);
    meta = fopen(path, "w"); if (!meta) { perror(path); return 1; }
    write_header(power_csv); write_header(temp_csv);
    fprintf(meta, "sample_id,split,n_chips,chip_specs_x_y_width_height_power_W,solver_iterations,max_temperature_rise_K,mean_temperature_rise_K\n");

    double powers[N * N], temps[N * N];
    double first_power[N * N], first_temp[N * N];
    int min_iters = 6000, max_iters = 0;
    double all_max = 0.0, all_mean = 0.0;

    for (int s = 0; s < SAMPLES; ++s) {
        memset(powers, 0, sizeof(powers)); memset(temps, 0, sizeof(temps));
        Chip chips[MAX_CHIPS];
        int nchips = randint(1, MAX_CHIPS);
        for (int c = 0; c < nchips; ++c) {
            int accepted = 0;
            for (int tries = 0; tries < 1000 && !accepted; ++tries) {
                Chip cand = {randint(2, 57), randint(2, 57), randint(6, 13), randint(6, 13), 0.05 + randunit() * 0.20};
                if (cand.x + cand.w > 62 || cand.y + cand.h > 62) continue;
                accepted = 1;
                for (int j = 0; j < c; ++j) if (overlaps(&cand, &chips[j])) accepted = 0;
                if (accepted) chips[c] = cand;
            }
            if (!accepted) { fprintf(stderr, "could not place chip\n"); return 2; }
            double per_cell = chips[c].watts / (chips[c].w * chips[c].h);
            for (int y = chips[c].y; y < chips[c].y + chips[c].h; ++y)
                for (int x = chips[c].x; x < chips[c].x + chips[c].w; ++x)
                    powers[y * N + x] += per_cell;
        }

        int iterations = 0;
        double max_temp = solve(powers, temps, &iterations);
        if (s == 0) {
            memcpy(first_power, powers, sizeof(first_power));
            memcpy(first_temp, temps, sizeof(first_temp));
        }
        double sum_temp = 0.0;
        for (int i = 0; i < N * N; ++i) sum_temp += temps[i];
        double mean_temp = sum_temp / (N * N);
        if (iterations < min_iters) min_iters = iterations;
        if (iterations > max_iters) max_iters = iterations;
        if (max_temp > all_max) all_max = max_temp;
        all_mean += mean_temp;

        char id[16]; snprintf(id, sizeof(id), "TM%03d", s + 1);
        fprintf(meta, "%s,%s,%d,\"", id, split_name(s), nchips);
        for (int c = 0; c < nchips; ++c)
            fprintf(meta, "%s%d_%d_%d_%d_%.3f", c ? "|" : "", chips[c].x, chips[c].y, chips[c].w, chips[c].h, chips[c].watts);
        fprintf(meta, "\",%d,%.5f,%.5f\n", iterations, max_temp, mean_temp);
        write_map(power_csv, s, powers, 1); write_map(temp_csv, s, temps, 0);
    }
    fclose(power_csv); fclose(temp_csv); fclose(meta);

    snprintf(path, sizeof(path), "%s/parameters.json", out);
    FILE *param = fopen(path, "w"); if (!param) { perror(path); return 1; }
    fprintf(param,
        "{\n  \"dataset\": \"ThermoMap preliminary synthetic dataset\",\n"
        "  \"version\": \"0.1\",\n  \"seed\": \"0x544845524d4f4d41\",\n"
        "  \"samples\": 120,\n  \"split\": {\"train\": 96, \"validation\": 12, \"test\": 12},\n"
        "  \"grid\": {\"height\": 64, \"width\": 64, \"spacing_m\": 0.001},\n"
        "  \"input\": \"power dissipated per cell in W; chip total power is distributed uniformly over its rectangular footprint\",\n"
        "  \"target\": \"steady-state temperature rise above ambient in K\",\n"
        "  \"chip_total_power_range_W\": [0.05, 0.25],\n"
        "  \"solver\": {\"equation\": \"-k*t*laplacian(theta) + h_eff*theta = q_flux\", \"boundary\": \"zero normal heat flux at board edges\", \"method\": \"red-black successive over-relaxation\", \"conductivity_W_mK\": 0.35, \"thickness_m\": 0.0016, \"effective_convection_W_m2K\": 20.0, \"omega\": 1.72, \"max_update_tolerance_K\": 1e-7, \"max_iterations\": 6000},\n"
        "  \"quality_summary\": {\"min_iterations\": %d, \"max_iterations\": %d, \"maximum_temperature_rise_K\": %.5f, \"mean_of_sample_mean_temperature_rise_K\": %.5f},\n"
        "  \"limitations\": [\"synthetic numerical solutions only\", \"idealized homogeneous board and simplified convection\", \"not experimentally measured PCB temperatures\", \"does not model transient heat flow, component-specific materials, vias, airflow or detailed geometry\"]\n}\n",
        min_iters, max_iters, all_max, all_mean / SAMPLES);
    fclose(param);

    snprintf(path, sizeof(path), "%s/preview.svg", out);
    FILE *svg = fopen(path, "w"); if (!svg) { perror(path); return 1; }
    double *p0 = first_power, *t0 = first_temp;
    double pmax = 0.0, tmax = 0.0;
    for (int i = 0; i < N * N; ++i) { if (p0[i] > pmax) pmax = p0[i]; if (t0[i] > tmax) tmax = t0[i]; }
    fprintf(svg, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1050\" height=\"510\" viewBox=\"0 0 1050 510\"><rect width=\"100%%\" height=\"100%%\" fill=\"#0b1220\"/><style>text{font-family:Arial,sans-serif;fill:#e8eef9}.sub{fill:#9fb0c9;font-size:14px}.title{font-size:22px;font-weight:700}.cap{font-size:12px;fill:#b6c5d9}</style><text x=\"525\" y=\"36\" text-anchor=\"middle\" class=\"title\">ThermoMap sample TM001 · synthetic steady-state example</text><text x=\"286\" y=\"70\" text-anchor=\"middle\" class=\"sub\">Input · chip power per grid cell (W)</text><text x=\"764\" y=\"70\" text-anchor=\"middle\" class=\"sub\">Target · temperature rise above ambient (K)</text>");
    for (int map = 0; map < 2; ++map) {
        double *v = map ? t0 : p0; double vmax = map ? tmax : pmax;
        int ox = map ? 572 : 94; int oy = 88; int cell = 6;
        for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
            double z = vmax > 0 ? v[y * N + x] / vmax : 0;
            int r = (int)(30 + 225 * z), g = (int)(43 + 110 * (1.0 - fabs(2.0*z - 1.0))), b = (int)(78 + 145 * (1.0-z));
            if (r > 255) r=255; if (g > 255) g=255; if (b > 255) b=255;
            fprintf(svg, "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"#%02x%02x%02x\"/>", ox+x*cell, oy+y*cell, cell, cell, r, g, b);
        }
        fprintf(svg, "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"none\" stroke=\"#8394ab\" stroke-width=\"1\"/>", ox, oy, N*cell, N*cell);
    }
    fprintf(svg, "<text x=\"94\" y=\"490\" class=\"cap\">One generated layout; all 120 samples are stored in the CSV files.</text><text x=\"956\" y=\"490\" text-anchor=\"end\" class=\"cap\">Idealized model · not measured hardware data</text></svg>\n");
    fclose(svg);
    printf("Generated %d samples (96 train / 12 validation / 12 test); iterations %d–%d; max ΔT %.3f K\n", SAMPLES, min_iters, max_iters, all_max);
    return 0;
}
