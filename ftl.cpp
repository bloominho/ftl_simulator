#include "header.h"
#include "address_translation.h"
#include "nand_command.h"

// FTL WRITE OPERATION
void FTL_Write(uint LSA, int length, char* data){
	char reg[5];	// DATA BUFFER FOR A SECTOR

	uint count = 0;	// OFFSET
	while(length > 0){
		uint LPA = get_LPA_From_LSA(LSA);
		uchar LPA_offset = get_LPA_Offset_From_LSA(LSA);
		uchar LPA_length = length > (uint)SECTOR_PER_PAGE-LPA_offset ? SECTOR_PER_PAGE-LPA_offset : length;

		// INITIALIZE REGISTER
		for(uint j=0;j<SECTOR_PER_PAGE;j++){
			reg[j] = '-';

		}
		
		// MOVE SECTOR DATA FROM DATA TO REG BUFFER
		for(uint j=0; j<LPA_length; j++){
			reg[LPA_offset + j] = data[count + j];
		}
		reg[4] = '\0';

		// WRITE
		if(find_Block(LPA)){
			// WE CANNOT WRITE AT DATA BLOCK
			// UPDATE THE PAGE WITH NEW DATA (POSSIBLY AT LOG BLOCK)
			update_page(LPA, reg);
		}
		else{
			// WRITE AT DATA BLOCK
			write_page(LPA, reg);
		}

		LSA = LSA - LPA_offset + SECTOR_PER_PAGE;
		length = length + LPA_offset - SECTOR_PER_PAGE;
		count += LPA_length;
	}
}

// FTL READ OPERATION
void FTL_Read(uint LSA, int length, char* data){
	char reg[5];

	uint k = 0;
	while(length > 0){
		uint LPA = get_LPA_From_LSA(LSA);	// PAGE ADDRESS
		uint LPA_offset = get_LPA_Offset_From_LSA(LSA);		// SECTOR #
		uint LPA_length = length > SECTOR_PER_PAGE-LPA_offset ? SECTOR_PER_PAGE-LPA_offset : length;
		uint flag = 0;

		if(LPA >= NUM_OF_LOGICAL_BLOCK * PAGE_PER_BLOCK){
			printf("error reading: inavailable address\n");
			system("pause");
			exit(1);
		}

		uint LBA = LPA / PAGE_PER_BLOCK;	// BLOCK ADDRESS
		uint PageNm = LPA % PAGE_PER_BLOCK; // PAGE #

		// FIND WHERE TO READ
		if(ftl->Blk_Table[LBA].has_log_block == 0){
			// DATA IS SAVED AT DATA BLOCK
			NAND_Command(NAND_READ, ftl->Blk_Table[LBA].pba, PageNm, (char*)reg);
		}else{
			// PAGE MAY BE SAVED AT LOG BLOCK -> CHECK LOG BLOCK IF PAGE IS STORED THERE
			uint log_addr = ftl->Blk_Table[LBA].log_block_address;
			for(uint i=0; i<ftl_log->Blk_Table[log_addr].top_page; i++){
				if(ftl_log->Blk_Table[log_addr].page[i].page_num == PageNm 
					&& ftl_log->Blk_Table[log_addr].page[i].state == PAGE_VALID){
						// PAGE FOUND AT LOG BLOCK -> READ DATA FROM LOG BLOCK
						NAND_Command(NAND_READ, ftl_log->Blk_Table[log_addr].pba, i, (char*)reg);
						flag=1;
						break;
				}
			}

			if(flag==0){
				// PAGE WASN'T FOUND AT LOG BLOCK -> READ FROM DATA BLOCK
				NAND_Command(NAND_READ, ftl->Blk_Table[LBA].pba, PageNm, (char*)reg);
			}
		}
		reg[4]='\0';


		for(uint j = LPA_offset; j < (LPA_offset+LPA_length); j++){
			// GATHER READ DATA INTO DATA
			data[(k++)] = reg[j];
		}
		LSA = LSA - LPA_offset + SECTOR_PER_PAGE;
		length = length + LPA_offset - SECTOR_PER_PAGE;
	}
	data[k] = '\0';
}

// EXECUTE FTL OPERATION
void FTL_Run(uint LSA, uint length, uint r_w, char* data){
	if(r_w){
		// READ
		FTL_Read(LSA, length, data);
	} else {
		// WRITE
		FTL_Write(LSA, length, data);
	}
}