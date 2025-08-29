#include "header.h"
#include "ftl.h"
#include "nand_command.h"
#include <chrono>
#include <iostream>

// FTL
FTL_t* ftl;
FTL_log_t* ftl_log;

// FOR SIMULATION MEASURINGS
int erase_counter[NUM_OF_TOTAL_BLOCK];
uint count_nand_program;
uint count_nand_read;
uint count_nand_erase;
uint number_of_free_block = NUM_OF_LOG_BLOCK;

int main() {
	FILE* trace_in = fopen("./data/trace_input.txt", "r");	// TRACE DATA
	FILE* result_out = fopen("./data/result.txt", "w");		// RESULT OUTPUT
	
	// 1. INITIALIZE FTL AND MEASUREMENTS
	initialization();
	// 2. INITIALIZE NAND STORAGE (FILE)
	init_NAND();

	auto start = std::chrono::high_resolution_clock::now();		// START MEASURING EXECUTION TIME

	int command_cnt = 0;			// # OF COMMANDS EXECUTED
	uint LSA, length, operation;	// COMMAND DATA
	while(fscanf(trace_in, "%d\t%d\t%d", &LSA, &length, &operation) != EOF){
		char* data = (char*)malloc(sizeof(char) * length + 1);	// DATA TO READ/STORED AT SSD

		// IF OPERATION IS WRITE -> READ DATA TO WRITE
		if(operation == 0){
			// WRITE OPERATION
			fscanf(trace_in,"\t");

			// READ DATA TO BE STORED -> data
			for(int i=0; i<length; i++){
				fscanf(trace_in,"%c",&data[i]);
			}

			// LAST DATA = NULL
			data[length] = '\0';
		}
		fscanf(trace_in,"\n");

		// RUN COMMAND
		FTL_Run(LSA, length, operation, data);

		// IF OPERATION IS READ -> PRINT DATA READ FROM SSD
		if(operation == 1){
			printf( "%s\n",data);
			fprintf(result_out, "%s\n",data);
		}

		command_cnt++;
		if(command_cnt%100==0)
			printf("%d th command \n",command_cnt);
		free(data);
	}
	
	auto end = std::chrono::high_resolution_clock::now();		// END MEASURING EXECUTION TIME
	std::chrono::duration<double, std::milli> elapsed = end - start;

	free(ftl);
	fclose(trace_in);
	fclose(result_out);

	// SIMULATION RESULTS: TIME
	double run1 = (double)count_nand_program * (double)tPROG;
	double run2 = count_nand_read * tR;
	double run3 = count_nand_erase * tBERS;
	double total_run = run1+run2+run3;
	
	// ERASE COUNT
	FILE *fp_er = fopen("./data/erase_count.txt","w");
	double average_erase = count_nand_erase / NUM_OF_TOTAL_BLOCK;
	double variation = 0;
	for(uint i=0; i < NUM_OF_TOTAL_BLOCK; i++){
		fprintf(fp_er,"pba : %d\t%d\n", i, erase_counter[i]);
		variation += ((erase_counter[i]-average_erase)*(erase_counter[i]-average_erase));
	}
	variation /= NUM_OF_TOTAL_BLOCK;

	// WEAR LEVELING
	FILE *fp_wear = fopen("./data/wear-leveling.txt","w");

	fprintf(fp_wear, "Running Time: %4.3f ms\n", elapsed.count());
	fprintf(fp_wear,"Variation of erase count : %lf \n",variation);
	fprintf(fp_wear,"Total # of program:	%d \t running time: %lf\n", count_nand_program, run1);
	fprintf(fp_wear,"Total # of read:	%d \t running time: %lf\n", count_nand_read, run2);
	fprintf(fp_wear,"Total # of erase:	%d \t running time: %lf\n", count_nand_erase, run3);

	printf("Running Time: %4.3f ms\n", elapsed.count());
	printf("Variation of erase count : %lf \n",variation);
	printf("Total # of program:	%d \t running time: %lf\n", count_nand_program, run1);
	printf("Total # of read:	%d \t running time: %lf\n", count_nand_read, run2);
	printf("Total # of erase:	%d \t running time: %lf\n", count_nand_erase, run3);

	std::cout << "Press Enter to continue..."; std::cin.get();
	
	return 0;
}