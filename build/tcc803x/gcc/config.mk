#########################################################
#
#	Telechips TCC803x MICOM SDK configuration 
#
#########################################################



#########################################################
# Predefined options
#########################################################
# Defaults
PRE_DEFINES:= -D TCC803x -D __GNU_C__

PRE_DEFINES += -D DMA_NC_SIZE=0x2000

CORE_NAME=ARM_CR5

# using for definnig bsp folder name on rules.mk
BSP_NAME=tcc803x
