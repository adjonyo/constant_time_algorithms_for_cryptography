

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/bike/bike.h"
#include "ctw_bike.h"

    #define DUDECT_IMPLEMENTATION
    #include <dudect.h>
    #define WORDS 193
#define BLOCK_BYTES 1541
#define D 71
#define T 134
#define PK_BYTES 1541
#define SK_BYTES 5223
#define CT_BYTES 1573

    #define NUMBER_OF_MEASUREMENTS 100
    // 'measurements' mode: number of batches of NUMBER_OF_MEASUREMENTS measurements to collect
    #ifndef NUMBER_OF_BATCHES
    #define NUMBER_OF_BATCHES 20
    #endif
    // 'measurements'/'statistics' modes: default file of the measurements
    #ifndef DUDECT_MEASUREMENTS_FILE
    #define DUDECT_MEASUREMENTS_FILE "bike_decoder_counters_at_least_not_constant_time_measurements.csv"
    #endif

    // Layout of the block of input data of one measurement: each random argument
    // has its own bytes, at an offset (in bytes) aligned for its type
    #define DUDECT_ALIGN_UP(offset, type) (((offset) + _Alignof(type) - 1) & ~(_Alignof(type) - 1))
    #define DUDECT_OFFSET_pa DUDECT_ALIGN_UP((size_t)0, uint64_t)
    #define DUDECT_END_pa (DUDECT_OFFSET_pa + (WORDS) * sizeof(uint64_t))
    #define DUDECT_OFFSET_sidx DUDECT_ALIGN_UP(DUDECT_END_pa, uint32_t)
    #define DUDECT_END_sidx (DUDECT_OFFSET_sidx + (D) * sizeof(uint32_t))
    #define DUDECT_OFFSET_sthreshold DUDECT_ALIGN_UP(DUDECT_END_sidx, uint32_t)
    #define DUDECT_END_sthreshold (DUDECT_OFFSET_sthreshold + (1) * sizeof(uint32_t))
    #define DUDECT_CHUNK_SIZE DUDECT_ALIGN_UP(DUDECT_ALIGN_UP(DUDECT_END_sthreshold, uint64_t), uint32_t)


    #ifndef DUDECT_STATISTICS_ONLY
    uint8_t do_one_computation(uint8_t *data) {

                    uint64_t pc[WORDS] = {0};

                    uint64_t *pa = (uint64_t *)(data + DUDECT_OFFSET_pa);
                    uint32_t *sidx = (uint32_t *)(data + DUDECT_OFFSET_sidx);
                    uint32_t sthreshold;
                    memcpy(&sthreshold, data + DUDECT_OFFSET_sthreshold, sizeof(sthreshold));
    	uint8_t ct_result = ctw_bike_decoder_counters_at_least_not_constant_time(pc, pa, sidx, sthreshold);
    	return ct_result;
    }


    void prepare_inputs(dudect_config_t *c, uint8_t *input_data, uint8_t *classes) {
    	randombytes_dudect(input_data, c->number_measurements * c->chunk_size);
    	for (size_t i = 0; i < c->number_measurements; i++) {
    		classes[i] = randombit();
    			if (classes[i] == 0) {
    				memset(input_data + (size_t)i * c->chunk_size, 0x00, c->chunk_size);
    			} else {
        // leave random
    			}
    		}
    	}
    #endif /* !DUDECT_STATISTICS_ONLY */


    int main(int argc, char **argv)
    {
    	(void)argc;
    	(void)argv;
    const size_t chunk_size = DUDECT_CHUNK_SIZE;
    	dudect_config_t config = {
    		.chunk_size = chunk_size,
    		.number_measurements = NUMBER_OF_MEASUREMENTS,
    	};
    	dudect_ctx_t ctx;

    	dudect_init(&ctx, &config);

    #if defined(DUDECT_MEASUREMENTS_ONLY)
    	// Measurements only: collect the execution times in a file, no statistics.
    	// usage: bike_decoder_counters_at_least_not_constant_time [MEASUREMENTS_FILE [NUMBER_OF_BATCHES]]
    	const char *measurements_file = (argc > 1) ? argv[1] : DUDECT_MEASUREMENTS_FILE;
    	long number_of_batches = (argc > 2) ? strtol(argv[2], NULL, 10) : NUMBER_OF_BATCHES;
    	long total_measurements = 0;
    	FILE *measurements = fopen(measurements_file, "w");
    	if (measurements == NULL) {
    		perror(measurements_file);
    		return 2;
    	}
    	for (long batch = 0; batch < number_of_batches; batch++) {
    		dudect_measure(&ctx);
    		long written = dudect_dump_measurements(&ctx, measurements);
    		if (written < 0) {
    			perror(measurements_file);
    			fclose(measurements);
    			return 2;
    		}
    		total_measurements += written;
    		fflush(measurements);
    	}
    	fclose(measurements);
    	printf("measurements only: %ld measurements (%ld batches) written to %s\n",
    	       total_measurements, number_of_batches, measurements_file);
    	dudect_free(&ctx);
    	return 0;
    #elif defined(DUDECT_STATISTICS_ONLY)
    	// Statistics only: run the statistical tests on measurements collected beforehand.
    	// usage: bike_decoder_counters_at_least_not_constant_time [MEASUREMENTS_FILE]
    	const char *measurements_file = (argc > 1) ? argv[1] : DUDECT_MEASUREMENTS_FILE;
    	FILE *measurements = fopen(measurements_file, "r");
    	if (measurements == NULL) {
    		perror(measurements_file);
    		return 2;
    	}
    	dudect_state_t state = DUDECT_NO_LEAKAGE_EVIDENCE_YET;
    	long loaded = 0;
    	long total_measurements = 0;
    	while (state == DUDECT_NO_LEAKAGE_EVIDENCE_YET
    	       && (loaded = dudect_load_measurements(&ctx, measurements)) > 0) {
    		total_measurements += loaded;
    		state = dudect_statistics(&ctx);
    	}
    	fclose(measurements);
    	if (loaded < 0) {
    		fprintf(stderr, "%s: malformed measurement after %ld valid measurements "
    		        "(expected lines like 'static,123' or 'random,456')\n",
    		        measurements_file, total_measurements);
    		dudect_free(&ctx);
    		return 2;
    	}
    	printf("statistics only: %ld measurements read from %s\n", total_measurements, measurements_file);
    	dudect_free(&ctx);
    	return (int)state;
    #else
    	dudect_state_t state = DUDECT_NO_LEAKAGE_EVIDENCE_YET;
    	while (state == DUDECT_NO_LEAKAGE_EVIDENCE_YET) {
    		state = dudect_main(&ctx);
    	}
    	dudect_free(&ctx);
    	return (int)state;
    #endif
    }

