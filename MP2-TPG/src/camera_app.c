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
#define XPS_GEM0_BASEADDR 0xE000B000U
#define XPS_SYS_CTRL_BASEADDR 0xF8000000U
#define XPS_GPIO_BASEADDR 0xE000A000U
//finish this once wrapper finishes

camera_config_t camera_config;

//uint16_t frameStore[32][1920*1080];
int frameCount;

volatile Xuint16 *pS2MM_Mem;
volatile Xuint16 *pMM2S_Mem;

int zoomFactor,Xpad,Ypad,Xinterpol,Yinterpol;
int Xvals[12] = {1,32,64,96,128,160,192,320,384,480,640,960};
int Yvals[12] = {1,18,36,54,72,90,108,180,216,270,360,540};

//ETERNET ! PARKER SAYS WILL FIX ! THTAT MIGHT ALSO EUITHER OR HEAP OR GLOBAL "PROBABLY FINE"
char buffers[128*1600];
char rx_descripters[8*128];
char tx_descripters[8*128];
// Main function. Initializes the devices and configures VDMA
int main() {
//	frameCount = 0;
//	camera_config_init(&camera_config);
//	fmc_imageon_enable(&camera_config);
	ethernet_enable();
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
    config->uNumFrames_HdmiFrameBuffer = XPAR_AXIVDMA_0_NUM_FSTORES;            // NUmber of VDMA Frame buffers




	//frame counting utils
	uint16_t *Tcc0Clk = (uint16_t *)(XPS_TTC0_BASEADDR);
    uint16_t *Tcc0 = (uint16_t *)(XPS_TTC0_BASEADDR + XTTCPS_CNT_CNTRL_OFFSET);

    //setup counter for frame timing
	//use internal clock for timing 111 Mhz
	//divide by maximum prescale of 2^(15 + 1) = 65,536
	//scaled clk = 1,693.72 Hz

    *Tcc0Clk = 0x001F;
    *Tcc0 = 0x0020;

    return;
}

//PS ethernet !
void ethernet_enable() {

	//Initialize the Controller, WHY NO WRITe ?
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x00), (0x0));        //Clear the Network Control register. Write 0x0 to gem.net_ctrl register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x00), (0x20));       //Clear the Statistics registers. Write a 1 to gem.net_ctrl[clear_stat_regs].
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x20), (0x0F));       //Clear the Status registers. Write a 1 to the Status registers. gem.rx_status = 0x0F
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x14), (0xFF));  	   //Clear the Status registers. Write a 1 to the Status registers. gem.tx_status = 0xFF.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x2C), (0x7FFFEFF));  //Disable all interrupts. Write 0x7FF_FEFF to the gem.intr_dis register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x18), (0x0));        //Clear the buffer queues. Write 0x0 to gem.rx_qbar register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x1C), (0x0));        //Clear the buffer queues. Write 0x0 to gem.tx_qbar register.

	//Configure the Controller
	//-Program the Network Configuration register (gem.net_cfg)
	//TODO: CONFIGURE ALL AT ONCE !
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x04), (0x2));         //Enable Full Duplex. Write a 1 to the gem.net_cfg[full_duplex] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x04), (0x400));       //Enable Gigabit mode. Write a 1 to the gem.net_cfg[gige_en] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x04), (0x1));         //Enable default speed for 100 Mbps. Write a 1 to the gem.net_cfg[speed] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x04), (0x00));        //Enable reception of broadcast frames. Write a 0 to the gem.net_cfg[no_broadcast] register to enable broadcast frames.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x04), (0x1000000));   //Enable promiscuous mode. Write a 1 to the gem.net_cfg[copy_all] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x04), (0x10));        //Enable TCP/IP checksum offload feature on receive. Write a 1 to the gem.net_cfg[rx_chksum_offld_en] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x04), (0x100000));    //Set the MDC clock divisor. Write the appropriate MDC clock divisor to the gem.net_cfg[mdc_clk_div] register.
	//-Set the MAC address
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x88), (0x35000001));  //Write to the gem.spec1_addr1_bot register. The least significant 32 bits of the MAC address go to gem.spec1_addr1_bot.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x8C), (0x000A));      //Write to the gem.spec1_addr1_top register. The most significant 16 bits of the MAC address go to gem.spec1_addr1_top.
	//-Program the DMA Configuration register (gem.dma_cfg)
	//TODO: CONFIGURE ALL AT ONCE !
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x10), (0x190000));    //Set the receive buffer size to 1,600 bytes. Write a value of 0x19 to the gem.dma_cfg[ahb_mem_rx_buf_size] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x10), (0x200));       //Set the receiver packet buffer memory size to the full configured addressable space of 8 KB. Write 0x3 to the gem.dma_cfg[rx_pktbuf_memsz_sel] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x10), (0x400));       //Set the transmitter packet buffer memory size to the full configured addressable space of 4 KB. Write 0x1 to the gem.dma_cfg[tx_pktbuf_memsz_sel] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x10), (0x800));       //Enable TCP/IP checksum generation offload on the transmitter. Write 0x1 to the gem.dma_cfg[csum_gen_offload_en] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x10), (0x00));        //Configure for Little Endian system. Write 0x0 to the gem.dma_cfg[ahb_endian_swp_pkt_en] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x10), (0x10));        //Configure AHB fixed burst length. Write 0x10 to the gem.dma_cfg[ahb_fixed_burst_len] register to use INCR16 AHB burst for higher performance.
	//-Program the Network Control Register (gem.net_ctrl)
	//TODO: CONFIGURE ALL AT ONCE !
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x00), (0x10));        //Enable MDIO. Write a 1 to the gem.net_ctrl[mgmt_port_en] register.
//	Xil_Out32((XPS_GEM0_BASEADDR) + (0x00), (0x8));         //Enable the Transmitter. Write a 1 to the gem.net_ctrl[tx_en] register.
//	Xil_Out32((XPS_GEM0_BASEADDR) + (0x00), (0x4));         //Enable the Receiver. Write a 1 to the gem.net_ctrl[rx_en] register

	//I/O Configuration
	//Write to the slcr.MIO_PIN{16:21} registers for the transmit signals.
	//This programs the MIO I/O buffers (GPIOB) for the four transmit data signals, transmit clock and transmit control signals.
	//Probably doesn't matter, already set up by PL.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x740), (0x0302)); //slcr.MIO_PIN[16], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the transmit clock signal.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x744), (0x0302)); //slcr.MIO_PIN[17], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the transmit data bit 0 signal.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x748), (0x0302)); //slcr.MIO_PIN[18], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the transmit data bit 1 signal.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x74C), (0x0302)); //slcr.MIO_PIN[19], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the transmit data bit 2 signal.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x750), (0x0302)); //slcr.MIO_PIN[20], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the transmit data bit 3 signal.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x754), (0x0302)); //slcr.MIO_PIN[21], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the transmit control signal.
//	//Write to the slcr.MIO_PIN{22:27} registers for the receive signals.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x758), (0x0302)); //slcr.MIO_PIN[22], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the receive clock signal.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x75C), (0x0302)); //slcr.MIO_PIN[23], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the receive clock signal.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x760), (0x0302)); //slcr.MIO_PIN[24], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the receive clock signal.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x764), (0x0302)); //slcr.MIO_PIN[25], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the receive clock signal.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x768), (0x0302)); //slcr.MIO_PIN[26], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the receive clock signal.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x76C), (0x0302)); //slcr.MIO_PIN[27], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, fast, and routes the receive clock signal.
//	//Write to slcr.MIO_PIN{52:53} registers for the management signals.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x7D0), (0x0280)); //slcr.MIO_PIN[52], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, slow, and routes the MDIO clock.
//	Xil_Out32((XPS_SYS_CTRL_BASEADDR) + (0x7D4), (0x0280)); //slcr.MIO_PIN[53], specifies lvcmos18 I/O type, disables internal pullup on IO buffer pin, slow, and routes the MDIO data.
	Xil_Out32((XPS_GPIO_BASEADDR) + (0xB00), (0x00000001)); //Write a value of 0x0000_0001 to the slcr.GPIOB register to enable the VREF internal generator.

	//Configure the Buffer Descriptors
	//-Recieve Buffer Descriptor List
	//Allocate a number (N) of buffers of X bytes in system memory, where X is the DMA buffer length programmed in the DMA Configuration register.
	//Each buffer descriptor is of 8 bytes length. Hence allocate an area of 8N bytes for the receive buffer descriptor list in system memory. This creates N entries in this list.
	memset(buffers, 0x00, sizeof(buffers));
	//SAYS TO ALLOCATE IN UN-CACHED MEMORY REGION, I HAVE NO IDEA WHERE THAT IS
	//Mark all entries in this list as owned by controller. Set bit 0 of word 0 of each buffer descriptor to 0.
	memset(rx_descripters, 0x00, sizeof(rx_descripters));
	//Mark the last descriptor in the buffer descriptor list with the wrap bit (bit 1 in word 0) set.
	memset(&rx_descripters[1008], 0x02, sizeof(char));
	//Write the base address of receive buffer descriptor list to controller register gem.rx_qbar.
	uint32_t rx_qbar = (u32)&rx_descripters << 2;
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x18), (rx_qbar));
	//Fill the addresses of the allocated buffers in the buffer descriptors (bits 31-2, Word 0)
	int next = 0;
	for(int i = 0; i < sizeof(buffers); i+=1600) {
		uint32_t buff_q_bar = (u32)(&buffers + i) << 2;
		*(&rx_descripters + next) = buff_q_bar;
		next+=8;
	}
	//Write the base address of this buffer descriptor list to the gem.rx_qbar register
	rx_qbar = (u32)&rx_descripters << 2;
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x18), (rx_qbar));
	//-Transmit Buffer Descriptor List
	//Each buffer descriptor is 8 bytes in length. Hence allocate an area of 8N bytes for the transmit buffer descriptor list in system memory which creates N entries in this list.
	//Mark all entries in this list as owned by the controller. Set bit[31] of word 1 to 0.
	memset(tx_descripters, 0x00, sizeof(tx_descripters));
	//Mark the last descriptor in the list with the wrap bit. Set bit[30] in word 1 to 1.
	memset(&tx_descripters[1023], 0x01, sizeof(char));
	//Write the base address of transmit buffer descriptor list to Controller register gem.tx_qbar.
	uint32_t tx_qbar = (u32)&tx_descripters << 2;
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x1C), (tx_qbar));

	//Configure Interrupts


	//Enable the Controller
	long destination = 0x000A35000002;
	long source = 0x000A35000001;
	short length = 0x0001;
	uint32_t data = 0xFF;
	memcpy(&buffers, &destination, sizeof(long));
	memcpy(&buffers[6], &source, sizeof(long));
	memcpy(&buffers[12], &length, sizeof(short));
	memcpy(&buffers[14], &data, sizeof(int));
//	memset(buffers, 0x000A35000002000A350000010001FFU, 15*sizeof(char)); //Write the Ethernet frame data in the allocated buffers. DOES NOT HAVE ETHERNET METADATA
//	memset(tx_descripters, &buffers, sizeof(int)); //Allocate buffer descriptor(s) for the Ethernet frame buffers. This involves setting bits 0-31 in the buffer descriptor word 0 with the address of the buffer.
	memset(&tx_descripters[3], 15*sizeof(char), sizeof(short)); //Allocate buffer descriptor(s) for the Ethernet frame buffers. This involves setting bits 0-13 in word 1 with the length of the buffer to be transmitted.
	memset(&tx_descripters[7], 0x00, sizeof(char));  //Clear the used bit (bit 31) in the word 1 of the allocated buffer descriptors.

	Xil_Out32((XPS_GEM0_BASEADDR) + (0x00), (0x8));         //Enable the Transmitter. Write a 1 to the gem.net_ctrl[tx_en] register.
	Xil_Out32((XPS_GEM0_BASEADDR) + (0x00), (0x4));         //Enable the Receiver. Write a 1 to the gem.net_ctrl[rx_en] register.

}

//Making the camera
void cameraInterface() {
//	int displayFrame = frameCount -1;
//	while(((swts & 0x00000001) == +1) &&  frameCount > 0){
//		for(int i=0; i < topRight; i++){
////			pMM2S_Mem[i+52] = frameStore[displayFrame][i];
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
////			frameStore[frameCount][i] = pS2MM_Mem[i];
//		}
//		for(int j=0; j < 24; j++){
//			for(int i=0; i < topRight; i++){
//				pMM2S_Mem[i+52] = frameStore[frameCount][i];
//			}
//		}
//		if(frameCount < 32)frameCount++;
//		else frameCount = 0;
//	}


}

//Digital zoom
//zoom in 2x, 4x, 8x
void zoom() {
	if(btns & 0x00000010){
		if(zoomFactor < 11)
			zoomFactor++;
		Xpad = Xvals[zoomFactor] * 2;
		Ypad = Yvals[zoomFactor] * 2;
		Xinterpol = 1920 / Xvals[zoomFactor];
		Yinterpol = 1080 / Yvals[zoomFactor];
	} else if (btns & 0x00000002) {
		if(zoomFactor > 0)
			zoomFactor--;
		Xpad = Xvals[zoomFactor] * 2;
		Ypad = Yvals[zoomFactor] * 2;
		Xinterpol = 1920 / Xvals[zoomFactor];
		Yinterpol = 1080 / Yvals[zoomFactor];
	}
}

// Main (SW) processing loop. Recommended to have an explicit exit condition
void camera_loop(camera_config_t *config) {

	Xuint32 parkptr;

	int i, j;
	zoomFactor = 0;
	Xpad = 0;
	Ypad = 0;
	Xinterpol = 0;
	Yinterpol = 0;

	xil_printf("Entering main SW processing loop\r\n");
	Xuint32 vdma_S2MM_DMACR, vdma_MM2S_DMACR;

	// Grab the DMA parkptr, and update it to ensure that when parked, the S2MM side is on frame 0, and the MM2S side on frame 1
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

	uint16_t *TccVal  = (uint16_t*)(XPS_TTC0_BASEADDR + XTTCPS_COUNT_VALUE_OFFSET); 

//	uint16_t r;
//	uint16_t g;
//	uint16_t b;
//
//	uint8_t y;
//	uint8_t chroma;

	uint32_t count_val;
	uint16_t value;
	uint16_t prev;
	uint16_t whole;
	uint16_t thousandths;
	float    fps;


	//y%2==0 is red line
	//y%2==1 is blue line
	//y%2 + x%2 ==1 is green pixel
	//
	prev = *TccVal;
	//demoscaing

	//all pairs that are even
	for (j = 0; j < 3000; j++){
		zoom();
		int X = Xpad/2;
		int Y = Ypad/2;
		int Xoff = Xpad/2;
		uint8_t yTemp,chroma;
		if(zoomFactor){
			for(i = 0; i < topRight + 1; i ++){
				if(((i % 1920) % Xinterpol== 0 || (i-1 % 1920) % Xinterpol == 0)   && ((i/1920) % Yinterpol == 0 || ((i/1920) + 1) % Yinterpol == 0)){//double interpol
					yTemp = ((pS2MM_Mem[Xoff + 1 + (1920 * Y)] & 0x00FF) + (pS2MM_Mem[Xoff + (1920 * Y)] & 0x00FF) + (pS2MM_Mem[Xoff + (1920 * (Y+1))] & 0x00FF) + (pS2MM_Mem[Xoff + 1 + (1920 * (Y+1))] & 0x00FF))/4;
					chroma = (((pS2MM_Mem[Xoff +  (1920 * (Y+1))] & 0xFF00) + (pS2MM_Mem[Xoff + (1920 * (Y))] & 0xFF00) + (pS2MM_Mem[Xoff + 1 + (1920 * (Y+1))] & 0xFF00) + (pS2MM_Mem[Xoff + 1 + (1920 * (Y))] & 0xFF00))/4) >> 8;
					pMM2S_Mem[i] = (chroma << 8) | yTemp;
				}else if((i % 1920) % Xinterpol == 0){//vertical interpol 1
					yTemp = ((pS2MM_Mem[X + (1920 * Y)] & 0x00FF) + (pS2MM_Mem[X - 2 + (1920 * Y)] & 0x00FF))/2;
					chroma = (((pS2MM_Mem[X + (1920 * Y)] & 0xFF00) + (pS2MM_Mem[X - 2 + (1920 * (Y))] & 0xFF00))/2) >> 8;
					pMM2S_Mem[i] = (chroma << 8) | yTemp;
				}else if((i-1 % 1920) % Xinterpol == 0){//vertical interpol 2
					yTemp = ((pS2MM_Mem[X + 1 + (1920 * Y)] & 0x00FF) + (pS2MM_Mem[X - 1 + (1920 * Y)] & 0x00FF))/2;
					chroma = (((pS2MM_Mem[X + 1 + (1920 * Y)] & 0xFF00) + (pS2MM_Mem[X - 1 + (1920 * (Y))] & 0xFF00))/2) >> 8;
					pMM2S_Mem[i] = (chroma << 8) | yTemp;
				}else if((i/1920) % Yinterpol == 0 || ((i/1920) + 1) % Yinterpol == 0){//lower case horizontal
					yTemp = ((pS2MM_Mem[ Xoff + (1920 * (Y+1))] & 0x00FF) + (pS2MM_Mem[ Xoff + (1920 * (Y))] & 0x00FF))/2;
					chroma = (((pS2MM_Mem[ Xoff + (1920 * (Y+1))] & 0xFF00) + (pS2MM_Mem[ Xoff + (1920 * (Y))] & 0xFF00))/2) >> 8;
					//pMM2S_Mem[i] = pS2MM_Mem[Xoff + (1920 * Y)];
					pMM2S_Mem[i] = (chroma << 8) | yTemp;
					Xoff++;
					if (Xoff > 1919-(Xpad/2)) {
						Xoff = Xpad/2;
					}
				}else{//original pixels
					Xoff = Xpad/2;
					pMM2S_Mem[i] = pS2MM_Mem[X + (1920 * Y)];
					if(X == (1919-(Xpad/2))){
						X=Xpad/2;
						Y++;
					}else{
						X++;
					}
				}
			}
		}else{
			memcpy(pMM2S_Mem,pS2MM_Mem,1920 * 1080 * 2);
		}
		cameraInterface();
		count_val = *TccVal;
		//overflow situation
		if (prev > count_val)
			value = count_val + 0xFFFF - prev;
		else {
			//take the current value - the start value
			value = count_val - prev;
		}
		// value of one frame in seconds !
		// fps
		fps = 1 / (float)(value);
		fps *= 1695;
		whole = fps;
		thousandths = (fps - whole) * 1000;
		xil_printf("fps: %X.%d\r\n", whole, thousandths);
		prev = count_val;
	}
	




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
