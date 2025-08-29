#include "header.h"
#include "struct.h"

void initialization()
{
	//--- 1. Initialize FTL of DATA Blocks
	ftl = (FTL_t*) malloc(sizeof(FTL_t));
	for(int i=0; i < NUM_OF_LOGICAL_BLOCK; i++){
		ftl->Blk_Table[i].is_free = BLOCK_FREE;
		ftl->Blk_Table[i].pba = i;
		ftl->Blk_Table[i].num_invalid_page = 0;
		ftl->Blk_Table[i].top_page = 0;
		ftl->Blk_Table[i].has_log_block = 0;
		ftl->Blk_Table[i].log_block_address = 0;
		ftl->Blk_Table[i].use_count = 0;
	}

	//--- 2. Initialize FTL of Log Blocks
	ftl_log = (FTL_log_t*) malloc(sizeof(FTL_log_t));
	for(int i=0; i < NUM_OF_LOG_BLOCK; i++){
		ftl_log->Blk_Table[i].is_free = BLOCK_FREE;
		ftl_log->Blk_Table[i].pba = NUM_OF_LOGICAL_BLOCK + i;
		ftl_log->Blk_Table[i].num_invalid_page = 0;
		ftl_log->Blk_Table[i].top_page = 0;
		ftl_log->Blk_Table[i].data_block_address = 0;
		ftl_log->Blk_Table[i].page = NULL;
		ftl_log->Blk_Table[i].num_free_page = 0;
		ftl_log->Blk_Table[i].use_count = 0;
	}

	//--- 3. For Simulation Measurements
	count_nand_program = 0;
	count_nand_read = 0;
	count_nand_erase = 0;
	for(int i=0; i < NUM_OF_TOTAL_BLOCK; i++){
		erase_counter[i]=0;
	}

}