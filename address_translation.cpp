#include "nand_command.h"
#include "address_translation.h"
#include "garbage_collection.h"

// WHETHER WE CAN WRITE THE PAGE AT THE DATA BLOCK
int find_Block(uint LPA){
	uint block_address = get_a_data_block(LPA);
	if(ftl->Blk_Table[block_address].top_page < (LPA % PAGE_PER_BLOCK))
		return 0; // TRUE
	else
		return 1; // FALSE
}

// SECTOR ADDRESS -> PAGE ADDRESS
uint get_LPA_From_LSA(uint LSA)
{
	return (LSA >> SECTOR_PER_PAGE_BIT) % MAX_LPA;
}

// SECTOR ADDRESS -> SECTOR #
uint get_LPA_Offset_From_LSA(uint LSA)
{
	return LSA % SECTOR_PER_PAGE;
}

// LPA -> DATA BLOCK HAS LOG BLOCK?
uint check_log_block(uint LPA)
{
	// WHICH BLOCK IS THAT PAGE IN?
	uint block_address = get_a_data_block(LPA);

	// DOES THAT DATA BLOCK HAVE A LOG BLOCK?
	return ftl->Blk_Table[block_address].has_log_block;
}

// LPA -> UPDATE THAT PAGE
void update_page(uint LPA, char* data)
{
	uint PPA; // Physical Page Address
	uint pagePrevLoc, PrevPageNum, prevPageBlock;
	uint LBA = LPA / PAGE_PER_BLOCK;
	char temp_data[5];

	//-- 1. GET PPA OF THE LOG BLOCK TO UPDATE
	if(!check_log_block(LPA)){
		// DOES NOT HAVE A LOG BLOCK
		// NEED TO GET A LOG BLOCK
		PPA = get_a_log_block(LPA, pagePrevLoc, PrevPageNum);

	}else{
		// THERE IS A LOG BLOCK
		if(ftl_log->Blk_Table[ ftl->Blk_Table[LBA].log_block_address].num_free_page == 0){
			// THE LOG BLOCK DOES NOT HAVE AN EMPTY PAGE -> Garbage Collection
			GarbageCollection(ftl->Blk_Table[LBA].log_block_address );

			// NOW, GET A NEW LOG BLOCK
			PPA = get_a_log_block(LPA, pagePrevLoc, PrevPageNum);

		}else{
			// THERE IS A LOG BLOCK AND IT HAS A FREE PAGE
			PPA = get_a_free_page(LPA, pagePrevLoc, PrevPageNum);

		}
	}

	// WHERE TO UPDATE
	uint NewPageBlock = get_a_data_block(PPA); // BLOCK #
	uint NewPageNum = PPA % PAGE_PER_BLOCK;	// PAGE # (within the block)
	uint i;
	
	// WHERE THE DATA ACTUALLY IS: DATA BLOCK of LOG BLOCK
	if(pagePrevLoc == DATA_BLOCK){
		prevPageBlock = ftl->Blk_Table[get_a_data_block(LPA)].pba;
	}else{
		prevPageBlock = NewPageBlock;
	}

	// WRITE DATA TO NEW LOCATION
	if(strstr(data,"-") != NULL){
		// SOME PART IS FROM THE OLD BLOCK (NOT UPDATED THIS TIME) -> READ AND FILL IN

		// 1. READ OLD DATA
		NAND_Command(NAND_READ, prevPageBlock, PrevPageNum, (char*)temp_data);
		temp_data[4]='\0';

		// 2. MERGE TWO DATA (FILL IN THE BLANK IN data)
		for(i=0; i<SECTOR_PER_PAGE; i++){
			if(data[i]=='-') data[i] = temp_data[i];
		}
	}

	// PROGRAM
	NAND_Command(NAND_PROGRAM, NewPageBlock, NewPageNum, data); // write the new data
}

// WRITE AT DATA BLOCK WITHOUT ANY CHECKS
void write_page(uint LPA, char* data)
{
	// GET PHYSICAL LOCATION
	uint LBA = get_a_data_block(LPA);
    uint PBA = ftl->Blk_Table[LBA].pba;
    uint page_address = LPA % PAGE_PER_BLOCK;

	// WRITE AT THE DATA BLOCK
    ftl->Blk_Table[LBA].is_free  = BLOCK_VALID;
    ftl->Blk_Table[LBA].top_page = page_address + 1;

    NAND_Command(NAND_PROGRAM, PBA, page_address, data);
}

// PAGE ADDRESS -> BLOCK #
uint get_a_data_block(uint LPA)
{
	return LPA / PAGE_PER_BLOCK;
}

// GET A NEW LOG BLOCK
uint get_a_log_block(uint LPA, uint& pagePrevLoc, uint& PrevPageNum)
{
	uint LBA = get_a_data_block(LPA);	// DATA BLOCK #

	// IF THERE IS ONE OR NO FREE LOG BLOCK
	// EMPTY A LOG BLOCK by GARBAGE COLLETION
	if(number_of_free_block <= 1){
		GarbageCollection();
	}
	
	// FIND A FREE LOG BLOCK
	// THAT IS USED THE LEAST
	uint log_block_address;	// THE CHOSEN LOG BLOCK
	uint min_use_count = UINT_MAX;
	for (uint i = 0; i < NUM_OF_LOG_BLOCK; i++) {
		if ((ftl_log->Blk_Table[i].is_free == BLOCK_FREE) && (ftl_log->Blk_Table[i].use_count < min_use_count)) {
			log_block_address = i;
			min_use_count = ftl_log->Blk_Table[i].use_count;
		}
	}

	// ASSIGN THE CHOSEN LOG BLOCK to DATA BLOCK
	ftl->Blk_Table[LBA].log_block_address = log_block_address; // Assign the log block to DATA block
	ftl->Blk_Table[LBA].has_log_block = 1;
	ftl->Blk_Table[LBA].num_invalid_page++;
	
	// MARK THE LOG BLOCK
	ftl_log->Blk_Table[log_block_address].is_free = BLOCK_VALID;
	number_of_free_block--;
	ftl_log->Blk_Table[log_block_address].data_block_address = LBA;
	ftl_log->Blk_Table[log_block_address].num_free_page = PAGE_PER_BLOCK-1;
	ftl_log->Blk_Table[log_block_address].top_page = 1;
	
	// PAGE MAPPING TABLE (LOG BLOCK's PAGE -> DATA BLOCK's PAGE)
	ftl_log->Blk_Table[log_block_address].page = (page_t*)malloc(sizeof(page_t)*(PAGE_PER_BLOCK));
	for(uint j=0; j<PAGE_PER_BLOCK; j++){
		ftl_log->Blk_Table[log_block_address].page[j].LPA = 0;
		ftl_log->Blk_Table[log_block_address].page[j].state = 0;
		ftl_log->Blk_Table[log_block_address].page[j].page_num = 0;
	}

	// DECREASE THE NUMBER OF FREE BLOCK LEFT

	// ASSIGN THE PAGE TO LOG BLOCK
	ftl_log->Blk_Table[log_block_address].page[0].state = PAGE_VALID;
	ftl_log->Blk_Table[log_block_address].page[0].page_num = LPA % PAGE_PER_BLOCK;

	pagePrevLoc = DATA_BLOCK;
	PrevPageNum = LPA % PAGE_PER_BLOCK;
	uint PPA = ftl_log->Blk_Table[log_block_address].pba * PAGE_PER_BLOCK;
	return PPA;	// PPA OF THE LOG BLOCK
}

// GET A FREE PAGE AT THE LOG BLOCK OF THE DATA BLOCK
// PREREQUISITE: THE DATA BLOCK MUST HAVE A LOG BLOCK
uint get_a_free_page(uint LPA, uint& pagePrevLoc, uint& PrevPageNum)
{
	uint LBA = get_a_data_block(LPA);		// BLOCK #
	uint PageNum = LPA % PAGE_PER_BLOCK;	// PAGE #
	uint log_block_address = ftl->Blk_Table[LBA].log_block_address; // LOG BLOCK OF THIS DATA BLOCK
	
	uint flag = 0;
	
	// CHECK IF THAT PAGE IS STORED AT LOG BLOCK
	for(uint i = 0; i < ftl_log->Blk_Table[log_block_address].top_page; i++){
		if(ftl_log->Blk_Table[log_block_address].page[i].page_num == PageNum
			&& ftl_log->Blk_Table[log_block_address].page[i].state == PAGE_VALID){
				pagePrevLoc = LOG_BLOCK;
				PrevPageNum=i;
				ftl_log->Blk_Table[log_block_address].page[i].state = PAGE_INVALID;
				ftl_log->Blk_Table[log_block_address].num_invalid_page++;
				flag = 1;
		}
	}

	// WAS STORED IN DATA BLOCK
	if(flag == 0){
		pagePrevLoc = DATA_BLOCK;
		PrevPageNum = PageNum;
		ftl->Blk_Table[LBA].num_invalid_page++;
	}
	
	// NOW THE TOP PAGE OF THE LOG BLOCK IS IN USE
	ftl_log->Blk_Table[log_block_address].page[ ftl_log->Blk_Table[log_block_address].top_page ].page_num = PageNum;
	ftl_log->Blk_Table[log_block_address].page[ ftl_log->Blk_Table[log_block_address].top_page ].state = PAGE_VALID;

	uint PPA = ftl_log->Blk_Table[log_block_address].pba * PAGE_PER_BLOCK + ftl_log->Blk_Table[log_block_address].top_page; // STORED PAGE

	// UPDATE BLOCK RECORD (OF THE LOG BLOCK)
	ftl_log->Blk_Table[log_block_address].top_page++;
	ftl_log->Blk_Table[log_block_address].num_free_page--;

	return PPA;
}

