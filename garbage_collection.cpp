#include "header.h"
#include "garbage_collection.h"
#include "nand_command.h"
#include "stdlib.h"

void GarbageCollection(int selected_victim){
	// RANDOMNLY EXECUTE swap_Block() TO DECREASE VARIANCE
	if (rand() % 100 < 25) {
		swap_Block();
	}
    
	uint victim_block = 0;		// BLOCK TO BE ERASED
	uint flag = 0;
	
	// SET VICTIM BLOCK
	if (selected_victim == -1) { 
		// IF VICTIM BLOCK IS NOT SPECIFIED AT selected_victim
		// FIND A BLOCK WITH MOST INVALID COUNT
		uint max_invalid_count = 0;
		for (uint i = 0;i < NUM_OF_LOG_BLOCK;i++) {
			if (ftl_log->Blk_Table[i].is_free != BLOCK_FREE && (max_invalid_count < ftl->Blk_Table[ftl_log->Blk_Table[i].data_block_address].num_invalid_page)) {
				victim_block = i;
				max_invalid_count = ftl->Blk_Table[ftl_log->Blk_Table[i].data_block_address].num_invalid_page;
			}
		}
	} else {
		victim_block = selected_victim;
	}

    // 1. DETERMINE GARBAGE TYPE: SWITCH / PARTIAL / FULL
	uint garbage_type = 3;		// 1: FULL MERGE, 2: PARTIAL MERGE, 3: SWITCH MERGE
	for (uint i = 0; i < ftl_log->Blk_Table[victim_block].top_page; i++) {
		if (ftl_log->Blk_Table[victim_block].page[i].page_num != i && ftl_log->Blk_Table[victim_block].page[i].state == PAGE_VALID) {
			garbage_type = 1; // FULL MERGE
			break;
		}
	}
	if (garbage_type == 3) {
		if (ftl_log->Blk_Table[victim_block].top_page != ftl->Blk_Table[ftl_log->Blk_Table[victim_block].data_block_address].top_page) {
			garbage_type = 2; // PARTIAL MERGE
		}
	}

	// 2. EXECUTE MERGE OPERATION
	if (garbage_type == 3) {
		// SWITCH MERGE
		uint LBA = ftl_log->Blk_Table[victim_block].data_block_address;

        // CHANGE LOG BLOCK TO DATA BLOCK
		uint temp_addr = ftl->Blk_Table[LBA].pba; 			// OLD DATA BLOCK ADDRESS
		uint temp_count = ftl->Blk_Table[LBA].use_count;	// OLD DATA BLOCK's USE COUNT

		ftl->Blk_Table[LBA].pba = ftl_log->Blk_Table[victim_block].pba;
		ftl->Blk_Table[LBA].use_count = ftl_log->Blk_Table[victim_block].use_count;
		ftl->Blk_Table[LBA].has_log_block = 0;
		ftl->Blk_Table[LBA].log_block_address = 0;
		ftl->Blk_Table[LBA].num_invalid_page = 0;
		ftl->Blk_Table[LBA].top_page = PAGE_PER_BLOCK;
		ftl->Blk_Table[LBA].is_free = BLOCK_VALID;

		// UPDATE THE NEW LOG BLOCK (which should be empty)
		ftl_log->Blk_Table[victim_block].pba = temp_addr;
		ftl_log->Blk_Table[victim_block].use_count = temp_count;
		erase_Block(victim_block);

	}else if (garbage_type == 2) {
		// PARTIAL MERGE
		uint LBA = ftl_log->Blk_Table[victim_block].data_block_address;

		// MOVE DATA FROM DATA BLOCK TO LOG BLOCK
		char temp_data[5];
		for (uint i = ftl_log->Blk_Table[victim_block].top_page; i < PAGE_PER_BLOCK; i++) {
            NAND_Command(NAND_READ, ftl->Blk_Table[LBA].pba, i, (char*)temp_data);
            temp_data[4] = '\0';
            NAND_Command(NAND_PROGRAM, ftl_log->Blk_Table[victim_block].pba, i, (char*)temp_data); // WRITE DATA FROM DATA BLOCK
		}

        // CHANGE LOG BLOCK TO DATA BLOCK
		uint temp_addr = ftl->Blk_Table[LBA].pba;
		uint temp_count = ftl->Blk_Table[LBA].use_count;

		ftl->Blk_Table[LBA].pba = ftl_log->Blk_Table[victim_block].pba;
		ftl->Blk_Table[LBA].use_count = ftl_log->Blk_Table[victim_block].use_count;
		ftl->Blk_Table[LBA].has_log_block = 0;
		ftl->Blk_Table[LBA].log_block_address = 0;
		ftl->Blk_Table[LBA].num_invalid_page = 0;
		ftl->Blk_Table[LBA].top_page = PAGE_PER_BLOCK;
		ftl->Blk_Table[LBA].is_free = BLOCK_VALID;

		// UPDATE THE NEW LOG BLOCK (which should be empty)
		ftl_log->Blk_Table[victim_block].pba = temp_addr;
		ftl_log->Blk_Table[victim_block].use_count = temp_count;
		erase_Block(victim_block);

	}else if(garbage_type == 1){
		// FULL MERGE
		uint LBA = ftl_log->Blk_Table[victim_block].data_block_address;

		// FIND A FREE BLOCK WITH SMALLEST USE COUNT
		uint free_log_block = UINT_MAX;
		uint min_use_count = UINT_MAX;
		for(uint i=0; i<NUM_OF_LOG_BLOCK; i++){
			if ((ftl_log->Blk_Table[i].is_free == BLOCK_FREE) && (ftl_log->Blk_Table[i].use_count < min_use_count)) {
				free_log_block = i;
				min_use_count = ftl_log->Blk_Table[i].use_count;
			}
		}

		// MOVE DATA FROM DATA&LOG BLOCK TO NEW BLOCK
		char temp_data[5];
		for(uint i=0; i<PAGE_PER_BLOCK; i++){ 
			flag = 0; // 0: STORED IN DATA BLOCK, 1: STORED IN LOG BLOCK

			// CHECK PAGES IN THE LOG BLOCK TO SEE IF IT IS STORED AT LOG BLOCK
			for(uint j=0; j<ftl_log->Blk_Table[victim_block].top_page; j++){
				if(ftl_log->Blk_Table[victim_block].page[j].page_num == i
					&& ftl_log->Blk_Table[victim_block].page[j].state == PAGE_VALID){
						// FOUND THE PAGE AT LOG BLOCK
						flag = 1;
						NAND_Command(NAND_READ, ftl_log->Blk_Table[victim_block].pba, j, (char*)temp_data);
						temp_data[4]='\0';
						NAND_Command(NAND_PROGRAM, ftl_log->Blk_Table[free_log_block].pba, i, (char*)temp_data);
						break;
				}
			}

			if(flag == 0){
				// DATA WASN'T FOUND AT LOG BLOCK
				// MOVE PAGE FROM DATA BLOCK TO NEW BLOCK
				NAND_Command(NAND_READ, ftl->Blk_Table[LBA].pba, i, (char*)temp_data);
				temp_data[4]='\0';
				NAND_Command(NAND_PROGRAM, ftl_log->Blk_Table[free_log_block].pba, i, (char*)temp_data);
			}
		}

		// ASSIGN MERGED BLOCK TO DATA BLOCK
		uint temp_addr = ftl->Blk_Table[LBA].pba;
		uint temp_count = ftl->Blk_Table[LBA].use_count;

		ftl->Blk_Table[LBA].pba = ftl_log->Blk_Table[free_log_block].pba;
		ftl->Blk_Table[LBA].use_count = ftl_log->Blk_Table[free_log_block].use_count;
		ftl->Blk_Table[LBA].has_log_block = 0;
		ftl->Blk_Table[LBA].log_block_address = 0;
		ftl->Blk_Table[LBA].num_invalid_page = 0;
		ftl->Blk_Table[LBA].top_page = PAGE_PER_BLOCK;
		ftl->Blk_Table[LBA].is_free = BLOCK_VALID;
		number_of_free_block--;

		ftl_log->Blk_Table[free_log_block].pba = temp_addr;
		ftl_log->Blk_Table[free_log_block].use_count = temp_count;

		erase_Block(free_log_block);
		erase_Block(victim_block);
	}
}

// ERASE A LOG BLOCK
void erase_Block(uint block){
	// INITIALIZE FTL
	free(ftl_log->Blk_Table[block].page);
	ftl_log->Blk_Table[block].is_free = BLOCK_FREE;
	ftl_log->Blk_Table[block].num_invalid_page = 0;
	ftl_log->Blk_Table[block].top_page = 0;
	ftl_log->Blk_Table[block].page = NULL;
	ftl_log->Blk_Table[block].data_block_address = 0;
	ftl_log->Blk_Table[block].num_free_page = PAGE_PER_BLOCK;
	ftl_log->Blk_Table[block].use_count = ftl_log->Blk_Table[block].use_count + 1;

	number_of_free_block++;
	NAND_Command(NAND_ERASE, ftl_log->Blk_Table[block].pba, 0, 0);
}

// SWITCH LESS USED DATA BLOCK WITH MANY USED LOG BLOCK
// TO REDUCE VARIANCE (WEAR LEVELING PURPOSE)
// NOTE LOG BLOCKS ARE USED MORE
void swap_Block() {
	// FIND A LESS USED DATA BLOCK
	uint LESS_USE_DATA_BLOCK_LBA=0;
	uint min_used_count = UINT_MAX;
	for (uint i = 0; i < NUM_OF_LOGICAL_BLOCK; i++) {
		if (ftl->Blk_Table[i].use_count < min_used_count) {
			LESS_USE_DATA_BLOCK_LBA = i;
			min_used_count = ftl->Blk_Table[i].use_count;
		}
	}

	// FIND A FREE & MANY USED LOG BLOCK
	int MANY_USE_LOG_BLOCK_LBA = UINT_MAX;
	uint max_used_count = 0;
	for (uint i = 0; i < NUM_OF_LOG_BLOCK; i++) {
		if (ftl_log->Blk_Table[i].is_free == BLOCK_FREE) {
			if (ftl_log->Blk_Table[i].use_count >= max_used_count) {
				MANY_USE_LOG_BLOCK_LBA = i;
				max_used_count = ftl_log->Blk_Table[i].use_count;
			}
		}
	}

	char temp_data[5];
	for (uint i = 0; i < PAGE_PER_BLOCK; i++) {
		// MOVE PAGE FROM DATA BLOCK TO NEW BLOCK
		NAND_Command(NAND_READ, ftl->Blk_Table[LESS_USE_DATA_BLOCK_LBA].pba, i, (char*)temp_data);
		temp_data[4] = '\0';
		NAND_Command(NAND_PROGRAM, ftl_log->Blk_Table[MANY_USE_LOG_BLOCK_LBA].pba, i, (char*)temp_data);
	}


	// INITIALIZE NEW BLOCK
	uint temp_addr = ftl->Blk_Table[LESS_USE_DATA_BLOCK_LBA].pba;
	uint temp_count = ftl->Blk_Table[LESS_USE_DATA_BLOCK_LBA].use_count;

	ftl->Blk_Table[LESS_USE_DATA_BLOCK_LBA].pba = ftl_log->Blk_Table[MANY_USE_LOG_BLOCK_LBA].pba;
	ftl->Blk_Table[LESS_USE_DATA_BLOCK_LBA].use_count = ftl_log->Blk_Table[MANY_USE_LOG_BLOCK_LBA].use_count;
	number_of_free_block--;

	ftl_log->Blk_Table[MANY_USE_LOG_BLOCK_LBA].pba = temp_addr;
	ftl_log->Blk_Table[MANY_USE_LOG_BLOCK_LBA].use_count = temp_count;
	erase_Block(MANY_USE_LOG_BLOCK_LBA);
}
