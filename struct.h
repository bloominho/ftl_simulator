#ifndef _STRUCT_H_
#define _STRUCT_H_

enum PAGE_STATE{
	PAGE_FREE    = 1,
	PAGE_VALID   = 2,
	PAGE_INVALID = 3,
};

enum BLOCK_STATE {
	BLOCK_FREE	=	0,
	BLOCK_VALID	=	1,
};

enum PREV_PAGE_LOCATION {
	DATA_BLOCK	=	0,
	LOG_BLOCK	=	1,
};

enum NAND_CMD{
	NAND_PROGRAM			= 1,
	NAND_READ				= 2,
	NAND_ERASE				= 3,
	NAND_COPY_BACK_READ		= 4,
	NAND_COPY_BACK_PROGRAM	= 5,
	NAND_RANDOM_DATA_INPUT  = 6
};



typedef struct{
	uint	LPA;
	uchar	state;				// 0: FREE, 1: VALID, 2: INVALID
	uint	page_num;
}page_t;						// PAGE


typedef struct{
	uchar	is_free;			// 0: FREE, 1: NOT FREE
	uint    pba;				// PHYSICAL BLOCK ADDRESS OF THIS BLOCK
	uchar	top_page;			// THE HIGHEST PAGE USED
	uchar	num_invalid_page; 	// NUMBER OF INVALID PAGES IN THIS BLOCK
	uchar	has_log_block;  	// 0: NO ASSIGNED LOG BLOCK, 1: HAS AN ASSIGNED LOG BLOCK
	uint	log_block_address;	// ADDRESS OF THE ASSIGNED LOG BLOCK
	uint	use_count;			// # OF TIMES THIS BLOCK IS USED (PHYSICALLY)
}data_blk_table_t; 				// DATA BLOCK

typedef struct{
	uchar	is_free;			// 0: FREE, 1: NOT FREE
	uint    pba;				// PHYSICAL BLOCK ADDRESS OF THIS BLOCK
	uchar	top_page;			// THE HIGHEST PAGE USED
	uchar	num_invalid_page;	// NUMBER OF INVALID PAGES IN THIS BLOCK
	page_t	*page;				// PAGE TABLE (LOG BLOCK's PAGE <-> DATA BLOCK's PAGE)
	uint	data_block_address; // ADDRESS OF THE CORRESPONDING DATA BLOCK
	uint	num_free_page;		// # OF FREE PAGES
	uint	use_count;			// # OF TIMES THIS BLOCK IS USED (PHYSICALLY)
}log_blk_table_t;  				// LOG BLOCK

// FTL FOR DATA BLOCK
typedef struct {
	data_blk_table_t		Blk_Table[NUM_OF_LOGICAL_BLOCK];
}FTL_t;

// FTL FOR LOB BLOCK
typedef struct {
	log_blk_table_t		Blk_Table[NUM_OF_LOG_BLOCK];
}FTL_log_t;

extern uint number_of_free_block;

// FOR SIMULATION RESULTS
extern uint count_nand_program;
extern uint count_nand_read;
extern uint count_nand_erase;

#endif