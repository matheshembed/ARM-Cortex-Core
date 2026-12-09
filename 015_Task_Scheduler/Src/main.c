#include <stdint.h>
#include <stdio.h>
#include "main.h"
#include "led.h"

void task_handler_1(void);
void task_handler_2(void);
void task_handler_3(void);
void task_handler_4(void);
void idle_task(void);

void init_systick_timer(uint32_t tick_hz);
__attribute__((naked)) void init_scheduler_stack(uint32_t sched_top_of_stack);
void init_tasks_stack(void);
void enable_processor_faults(void);
__attribute__((naked)) void switch_sp_to_psp(void);
uint32_t get_psp_value(void);
void save_psp_value(uint32_t current_psp_value);
void update_next_task(void);
void schedule(void);
void task_delay(uint32_t tick_count);
void update_global_tick_count(void);
void unblock_tasks(void);

// Task Control Block (TCB)
typedef struct
{
	uint32_t psp_value;
	uint32_t block_count;
	uint8_t  current_state;
	void (*task_handler)(void);
} TCB_t;

TCB_t user_tasks[MAX_TASKS];

// Tracks the current task running on the CPU (0 = idle_task, 1..4 = user tasks)
uint8_t current_task = 1;

/* This variable gets updated from SysTick_Handler on every SysTick interrupt */
uint32_t g_tick_count = 0;

uint32_t get_psp_value(void)
{
	return user_tasks[current_task].psp_value;
}

void save_psp_value(uint32_t current_psp_value)
{
	user_tasks[current_task].psp_value = current_psp_value;
}

void update_next_task(void)
{
	int state = TASK_BLOCKED_STATE;

	for(int i = 0; i < MAX_TASKS; i++)
	{
		current_task++;
		current_task %= MAX_TASKS;
		state = user_tasks[current_task].current_state;
		if((state == TASK_READY_STATE) && (current_task != 0))
			break;
	}

	if(state != TASK_READY_STATE)
		current_task = 0;
}

void idle_task(void)
{
	while(1);
}

void schedule(void)
{
	// Pend the PendSV exception (ICSR bit 28 = PENDSVSET)
	uint32_t *pICSR = (uint32_t*)0xE000ED04;
	*pICSR |= (1 << 28);
}

int main(void)
{
	enable_processor_faults();

	init_scheduler_stack(SCHED_STACK_START);

	init_tasks_stack();

	led_init_all();

	init_systick_timer(TICK_HZ);

	switch_sp_to_psp();

	task_handler_1();

	while(1);
}

void task_handler_1(void)
{
	while(1)
	{
		//printf("This is Task Handler 1\n");
		led_on(LED_PC0);
		delay(DELAY_COUNT_1S);
		led_off(LED_PC0);
		delay(DELAY_COUNT_1S);
	}
}

void task_handler_2(void)
{
	while(1)
	{
		//printf("This is Task Handler 2\n");
		led_on(LED_PC1);
		delay(DELAY_COUNT_500MS);
		led_off(LED_PC1);
		delay(DELAY_COUNT_500MS);
	}
}

void task_handler_3(void)
{
	while(1)
	{
		//printf("This is Task Handler 3\n");
		led_on(LED_PC2);
		delay(DELAY_COUNT_250MS);
		led_off(LED_PC2);
		delay(DELAY_COUNT_250MS);
	}
}

void task_handler_4(void)
{
	while(1)
	{
		//printf("This is Task Handler 4\n");
		led_on(LED_PC3);
		delay(DELAY_COUNT_125MS);
		led_off(LED_PC3);
		delay(DELAY_COUNT_125MS);
	}
}

void init_systick_timer(uint32_t tick_hz)
{
	uint32_t *pSRVR = (uint32_t *)0xE000E014;
	uint32_t *pSCSR = (uint32_t *)0xE000E010;
	uint32_t count_value = (SYSTICK_TIM_CLK / tick_hz) - 1; // SYSTICK_TIM_CLK is 16MHz and count_value is the reload value
	// Refer SYSTICK_RVR - SysTick Reload Value Register

	// Clear the value of SVR
	*pSRVR &= ~(0x00FFFFFF);

	// Load the value into SVR
	*pSRVR |= count_value;

	// Do some setting
	*pSCSR |= (1 << 1); // Enables SysTick exception request
	*pSCSR |= (1 << 2); // Indicates the clock source: processor clock source

	// Enable the SysTick
	*pSCSR |= (1 << 0); // Enables the counter
}

// This is our context switcher triggered via PendSV exception
__attribute__((naked)) void PendSV_Handler(void)
{
	// Save the context of the current task

	// 1. Get current running task's PSP value
	__asm volatile("MRS R0,PSP");

	// 2. Using the PSP value store SF2 (R4 to R11)
	__asm volatile("STMDB R0!, {R4-R11}");
	// STMDB: Store Multiple Registers, Decrement Before

	__asm volatile("PUSH {LR}");

	// 3. Save the current value of PSP
	__asm volatile("BL save_psp_value");

	// Retrieve the context of next task

	// 1. Decide next task to run
	__asm volatile("BL update_next_task");

	// 2. Get its past PSP value
	__asm volatile("BL get_psp_value");

	// 3. Using the PSP value retrieve SF2 (R4 to R11)
	__asm volatile("LDMIA R0!,{R4-R11}");
	// LDMIA: Load Multiple Registers, Increment After

	// 4. Update PSP and exit
	__asm volatile("MSR PSP,R0");

	__asm volatile("POP {LR}");

	__asm volatile("BX LR");
}

void update_global_tick_count(void)
{
	g_tick_count++;
}

void unblock_tasks(void)
{
	for(int i = 1; i < MAX_TASKS; i++)
	{
		if(user_tasks[i].current_state != TASK_READY_STATE)
		{
			if(user_tasks[i].block_count == g_tick_count)
			{
				user_tasks[i].current_state = TASK_READY_STATE;
			}
		}
	}
}

void SysTick_Handler(void)
{
	uint32_t *pICSR = (uint32_t*)0xE000ED04;

	update_global_tick_count();

	unblock_tasks();

	// Pend the PendSV exception
	*pICSR |= (1 << 28);
}

__attribute__((naked)) void init_scheduler_stack(uint32_t sched_top_of_stack)
{
	__asm volatile("MSR MSP,%0" : : "r" (sched_top_of_stack) : );
	__asm volatile("BX LR"); // Branch Indirect (BX)
}

void init_tasks_stack(void)
{
	user_tasks[0].current_state = TASK_READY_STATE;
	user_tasks[1].current_state = TASK_READY_STATE;
	user_tasks[2].current_state = TASK_READY_STATE;
	user_tasks[3].current_state = TASK_READY_STATE;
	user_tasks[4].current_state = TASK_READY_STATE;

	user_tasks[0].psp_value = IDLE_STACK_START;
	user_tasks[1].psp_value = T1_STACK_START;
	user_tasks[2].psp_value = T2_STACK_START;
	user_tasks[3].psp_value = T3_STACK_START;
	user_tasks[4].psp_value = T4_STACK_START;

	user_tasks[0].task_handler = idle_task;
	user_tasks[1].task_handler = task_handler_1;
	user_tasks[2].task_handler = task_handler_2;
	user_tasks[3].task_handler = task_handler_3;
	user_tasks[4].task_handler = task_handler_4;

	uint32_t *pPSP;
	for(int i = 0; i < MAX_TASKS; i++)
	{
		pPSP = (uint32_t *)user_tasks[i].psp_value;
		pPSP--; // The stack decrements first then stores the value (Full Descending)
		*pPSP = DUMMY_XPSR; // 0x01000000 (T-bit = 1)

		pPSP--; // PC
		*pPSP = (uint32_t)user_tasks[i].task_handler;

		pPSP--; // LR
		*pPSP = 0xFFFFFFFD; // EXC_RETURN: return to Thread mode, use PSP

		for(int j = 0; j < 13; j++)
		{
			pPSP--;
			*pPSP = 0;
		}

		user_tasks[i].psp_value = (uint32_t)pPSP;
	}
}

void enable_processor_faults(void)
{
	uint32_t *pSHCSR = (uint32_t *)0xE000ED24;

	*pSHCSR |= (1 << 16); // Memory Manage Fault
	*pSHCSR |= (1 << 17); // Bus Fault
	*pSHCSR |= (1 << 18); // Usage Fault
}

__attribute__((naked)) void switch_sp_to_psp(void)
{
	// Preserve LR which connects back to main
	__asm volatile("PUSH {LR}");

	// Get the value of PSP of current_task
	__asm volatile("BL get_psp_value");

	// Initialize PSP
	__asm volatile("MSR PSP,R0");

	// Pop back LR value
	__asm volatile("POP {LR}");

	// Change SP to PSP using CONTROL register (SPSEL = 1)
	__asm volatile("MOV R0,#0X02");
	__asm volatile("MSR CONTROL,R0");
	__asm volatile("BX LR");
}

void task_delay(uint32_t tick_count)
{
	// Disable interrupt (critical section)
	INTERRUPT_DISABLE();

	if(current_task)
	{
		user_tasks[current_task].block_count = g_tick_count + tick_count;
		user_tasks[current_task].current_state = TASK_BLOCKED_STATE;
		schedule();
	}

	// Enable interrupt
	INTERRUPT_ENABLE();
}

void HardFault_Handler(void)
{
	printf("Exception: Hard Fault\t\n");
	while(1);
}

void MemManage_Handler(void)
{
	printf("Exception: Mem Manage Fault\t\n");
	while(1);
}

void BusFault_Handler(void)
{
	printf("Exception: Bus Fault\t\n");
	while(1);
}
