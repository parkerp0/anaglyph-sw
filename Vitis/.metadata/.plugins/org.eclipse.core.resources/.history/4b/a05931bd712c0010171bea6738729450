/*****************************************************************************
 * Joseph Zambreno
 * Phillip Jones
 *
 * Department of Electrical and Computer Engineering
 * Iowa State University
 *****************************************************************************/

/*****************************************************************************
 * camera_app.c - main camera application code. The camera configures the various
 * video in and video out peripherals, and (optionally) performs some
 * image processing on data coming in from the vdma.
 *
 *
 * NOTES:
 * 02/04/14 by JAZ::Design created.
 *****************************************************************************/

#include "camera_app.h"

#define topLeft ((1920 * 1080) - 1919)
#define topRight (1920 * 1080) -1

#define btns (*(volatile uint32_t*)XPAR_GPIO_0_BASEADDR)
#define swts (*(volatile uint32_t*)(XPAR_GPIO_0_BASEADDR + 0x08))



//finish this once wrapper finishes

camera_config_t camera_config;

//uint16_t frameStore[32][1920*1080];
//int frameCount;

volatile Xuint16 *pS2MM_Mem;
volatile Xuint16 *pMM2S_Mem;



// Main function. Initializes the devices and configures VDMA
int cam_init() {
//	frameCount = 0;
//	xil_printf("Entering cam init\r\n");
	camera_config_init(&camera_config);
	fmc_imageon_enable(&camera_config);
//	camera_loop(&camera_config);

	return 0;
}

// Initialize the camera configuration data structure
void camera_config_init(camera_config_t *config) {

    config->uBaseAddr_IIC_FmcIpmi =  XPAR_FMC_IPMI_ID_EEPROM_0_BASEADDR;   // Device for reading HDMI board IPMI EEPROM information
    config->uBaseAddr_IIC_FmcImageon = XPAR_FMC_IMAGEON_IIC_0_BASEADDR;    // Device for configuring the HDMI board

    // Uncomment when using VITA Camera for Video input
    config->uBaseAddr_VITA_SPI = XPAR_ONSEMI_VITA_SPI_0_S00_AXI_BASEADDR;  // Device for configuring the Camera sensor
    config->uBaseAddr_VITA_CAM = XPAR_ONSEMI_VITA_CAM_0_S00_AXI_BASEADDR;  // Device for receiving Camera sensor data


    // Uncomment when using the TPG for Video input
    //config->uBaseAddr_TPG_PatternGenerator = XPAR_V_TPG_0_S_AXI_CTRL_BASEADDR; // TPG Device

    config->uDeviceId_VTC_tpg   = XPAR_V_TC_0_DEVICE_ID;                        // Video Timer Controller (VTC) ID
    config->uDeviceId_VDMA_HdmiFrameBuffer = XPAR_AXI_VDMA_0_DEVICE_ID;         // VDMA ID
    config->uBaseAddr_MEM_HdmiFrameBuffer = XPAR_DDR_MEM_BASEADDR + 0x10000000; // VDMA base address for Frame buffers
    //this line goes into the algo for frame buffer location
    config->uNumFrames_HdmiFrameBuffer = XPAR_AXIVDMA_0_NUM_FSTORES;            // NUmber of VDMA Frame buffers




	//frame counting utils
//	uint16_t *Tcc0Clk = (uint16_t *)(XPS_TTC0_BASEADDR);
//    uint16_t *Tcc0 = (uint16_t *)(XPS_TTC0_BASEADDR + XTTCPS_CNT_CNTRL_OFFSET);

    //setup counter for frame timing
	//use internal clock for timing 111 Mhz
	//divide by maximum prescale of 2^(15 + 1) = 65,536
	//scaled clk = 1,693.72 Hz

//    *Tcc0Clk = 0x001F;
//    *Tcc0 = 0x0020;

    return;
}

//Making the camera
//void cameraInterface() {
//	int displayFrame = frameCount -1;
//	while(((swts & 0x00000001) == +1) &&  frameCount > 0){
//		for(int i=0; i < topRight; i++){
//			pMM2S_Mem[i+52] = frameStore[displayFrame][i];
//		}
//		if(btns & 0x00000004){
//
//			displayFrame--;
//			if(displayFrame < 0)displayFrame = frameCount -1;
//		}else if(btns & 0x00000008){
//			displayFrame++;
//			if(displayFrame == frameCount)displayFrame = 0;
//		}
//
//	}
//	if(btns & 0x00000001){
//		for(int i=0; i < topRight; i++){
//			frameStore[frameCount][i] = pS2MM_Mem[i];
//		}
//		for(int j=0; j < 24; j++){
//			for(int i=0; i < topRight; i++){
//				pMM2S_Mem[i+52] = frameStore[frameCount][i];
//			}
//		}
//		if(frameCount < 32)frameCount++;
//		else frameCount = 0;
//	}
//
//
//}
//
//// Main (SW) processing loop. Recommended to have an explicit exit condition

#define XAXIVDMA_TX_OFFSET      0x00000000	/**< TX channel registers base */
#define XAXIVDMA_RX_OFFSET      0x00000030	/**< RX channel registers base */
#define XAXIVDMA_PARKPTR_OFFSET 0x00000028  /**< Park Pointer Register */
#define XAXIVDMA_VERSION_OFFSET 0x0000002C  /**< Version register */

/* This set of registers are applicable for both channels. Use
 * XAXIVDMA_TX_OFFSET for the TX channel, and XAXIVDMA_RX_OFFSET for the
 * RX channel
 */
#define XAXIVDMA_CR_OFFSET    	0x00000000	 /**< Channel control */
#define XAXIVDMA_SR_OFFSET    	0x00000004	 /**< Status */
#define XAXIVDMA_CDESC_OFFSET 	0x00000008	 /**< Current descriptor pointer */
#define XAXIVDMA_TDESC_OFFSET	0x00000010	 /**< Tail descriptor pointer */
#define XAXIVDMA_HI_FRMBUF_OFFSET	0x00000014 	 /**< 32 FrameBuf Sel*/
#define XAXIVDMA_FRMSTORE_OFFSET	0x00000018	 /**< Frame Store */
#define XAXIVDMA_BUFTHRES_OFFSET	0x0000001C	 /**< Line Buffer Thres */
#define XAXIVDMA_MM2S_ADDR_OFFSET 0x00000050 /**< MM2S channel Addr */
#define XAXIVDMA_S2MM_ADDR_OFFSET 0x000000A0 /**< S2MM channel Addr */
#define XAXIVDMA_VFLIP_OFFSET     0x000000EC /**< Enable Vertical Flip Register */

#define XPAR_AXI_VDMA_0_BASEADDR 0x43000000

void camera_loop(camera_config_t *config) {

	Xuint32 parkptr;

	//int i, j;


	xil_printf("Entering main SW processing loop\r\n");
	Xuint32 vdma_S2MM_DMACR, vdma_MM2S_DMACR;

	// Grab the DMA parkptr, and update it to ensure that when parked, the S2MM side is on frame 0, and the MM2S side on frame 1

//	(volatile Xuint32*) (XPAR_AXI_VDMA_0_BASEADDR + XAXIVDMA_RX_OFFSET + XAXIVDMA_CR_OFFSET) = 0;
//	(volatile Xuint32*) (XPAR_AXI_VDMA_0_BASEADDR + XAXIVDMA_RX_OFFSET + XAXIVDMA_S2MM_ADDR_OFFSET) = 0;
//	(volatile Xuint32*) (XPAR_AXI_VDMA_0_BASEADDR + XAXIVDMA_RX_OFFSET + XAXIVDMA_MM2S_ADDR_OFFSET) = 0;


	parkptr = XAxiVdma_ReadReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_PARKPTR_OFFSET);
	parkptr &= ~XAXIVDMA_PARKPTR_READREF_MASK;
	parkptr &= ~XAXIVDMA_PARKPTR_WRTREF_MASK;
	parkptr |= 0x1;
	XAxiVdma_WriteReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_PARKPTR_OFFSET, parkptr);


	// Grab the DMA Control Registers, and clear circular park mode.
	vdma_MM2S_DMACR = XAxiVdma_ReadReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_TX_OFFSET+XAXIVDMA_CR_OFFSET);
	XAxiVdma_WriteReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_TX_OFFSET+XAXIVDMA_CR_OFFSET, vdma_MM2S_DMACR & ~XAXIVDMA_CR_TAIL_EN_MASK);
	vdma_S2MM_DMACR = XAxiVdma_ReadReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_RX_OFFSET+XAXIVDMA_CR_OFFSET);
	XAxiVdma_WriteReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_RX_OFFSET+XAXIVDMA_CR_OFFSET, vdma_S2MM_DMACR & ~XAXIVDMA_CR_TAIL_EN_MASK);


	// Pointers to the S2MM memory frame and M2SS memory frame
	pS2MM_Mem = (Xuint16 *)XAxiVdma_ReadReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_S2MM_ADDR_OFFSET+XAXIVDMA_START_ADDR_OFFSET);
	pMM2S_Mem = (Xuint16 *)XAxiVdma_ReadReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_MM2S_ADDR_OFFSET+XAXIVDMA_START_ADDR_OFFSET+4);


	xil_printf("Start processing 1000 frames!\r\n");
	xil_printf("pS2MM_Mem = %X\n\r", pS2MM_Mem);
	xil_printf("pMM2S_Mem = %X\n\r", pMM2S_Mem);

//	uint16_t *TccVal  = (uint16_t*)(XPS_TTC0_BASEADDR + XTTCPS_COUNT_VALUE_OFFSET);

//	uint16_t r;
//	uint16_t g;
//	uint16_t b;
//
//	uint8_t y;
//	uint8_t chroma;

//	uint32_t count_val;
//	uint16_t value;
//	uint16_t prev;
//	uint16_t whole;
//	uint16_t thousandths;
//	float    fps;


	//y%2==0 is red line
	//y%2==1 is blue line
	//y%2 + x%2 ==1 is green pixel

//	prev = *TccVal;
	//demoscaing
//	for (j = 0; j < 3000; j++){
//		for(i = 0; i < topRight + 1; i ++){
//			pMM2S_Mem[i+52] = pS2MM_Mem[i];
//			}
//			cameraInterface();
//			count_val = *TccVal;
			//overflow situation
//			if (prev > count_val)
//				value = count_val + 0xFFFF - prev;
//			else {
//				//take the current value - the start value
//				value = count_val - prev;
//			}
//			// value of one frame in seconds !
//			// fps
//			fps = 1 / (float)(value);
//			fps *= 1695;
//			whole = fps;
//			thousandths = (fps - whole) * 1000;
//			xil_printf("fps: %X.%d\r\n", whole, thousandths);
//			prev = count_val;
//	}





	// Grab the DMA Control Registers, and re-enable circular park mode.
	vdma_MM2S_DMACR = XAxiVdma_ReadReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_TX_OFFSET+XAXIVDMA_CR_OFFSET);
	XAxiVdma_WriteReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_TX_OFFSET+XAXIVDMA_CR_OFFSET, vdma_MM2S_DMACR | XAXIVDMA_CR_TAIL_EN_MASK);
	vdma_S2MM_DMACR = XAxiVdma_ReadReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_RX_OFFSET+XAXIVDMA_CR_OFFSET);
	XAxiVdma_WriteReg(config->vdma_hdmi.BaseAddr, XAXIVDMA_RX_OFFSET+XAXIVDMA_CR_OFFSET, vdma_S2MM_DMACR | XAXIVDMA_CR_TAIL_EN_MASK);


	xil_printf("Main SW processing loop complete!\r\n");

	sleep(5);

	// Uncomment when using TPG for Video input
	//fmc_imageon_disable_tpg(config);

	sleep(1);


	return;
}
