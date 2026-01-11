#include "minirisc.h"
#include "platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static int32_t sign_extend(uint32_t value, int bits)
{
    int32_t res = (int32_t)value;
    if (value & (1 << (bits - 1))) {
        res |= (-1 << bits);
    }
    return res;
}

minirisc_t* minirisc_new(uint32_t initial_PC, platform_t *platform)
{
    minirisc_t *mini = (minirisc_t *)malloc(sizeof(minirisc_t));
    if (!mini) {
        fprintf(stderr, "erreur dans l'allocation de processeur\n");
        return NULL;
    }

    mini->PC = initial_PC;
    mini->IR = 0;
    mini->next_PC = initial_PC + 4;
    mini->platform = platform;
    mini->halt = 0;

    for (int i = 0; i < 32; i++) {
        mini->regs[i] = 0;
    }

    return mini;
}

void minirisc_free(minirisc_t *mini)
{
    if (mini) {
        free(mini);
    }
}

void minirisc_fetch(minirisc_t *mini)
{
    uint32_t instr = 0;
    if (platform_read(mini->platform, ACCESS_WORD, mini->PC, &instr) != 0) {
        fprintf(stderr, "erreur de fetch a PC 0x%08x\n", mini->PC);
        mini->halt = 1;
        return;
    }
    mini->IR = instr;
}

void minirisc_decode_and_execute(minirisc_t *mini)
{
    uint32_t ir = mini->IR;
    uint8_t opcode = ir & 0x7F;
    uint8_t rd = (ir >> 7) & 0x1F;   
    uint8_t rs1 = (ir >> 15) & 0x1F;
    uint8_t rs2 = (ir >> 20) & 0x1F;  
    uint8_t funct3 = (ir >> 12) & 0x07;  
    uint8_t funct7 = (ir >> 25) & 0x7F;  

    int32_t imm_i = sign_extend((ir >> 20), 12);    
    int32_t imm_s = sign_extend(((ir >> 25) << 5) | ((ir >> 7) & 0x1F), 12);  
    int32_t imm_b = sign_extend(  
        ((ir >> 31) << 12) | (((ir >> 7) & 0x01) << 11) |
        (((ir >> 25) & 0x3F) << 5) | (((ir >> 8) & 0x0F) << 1), 13);  
    int32_t imm_u = sign_extend(ir & 0xFFFFF000, 32);   
    int32_t imm_j = sign_extend(
        ((ir >> 31) << 20) | (((ir >> 12) & 0xFF) << 12) |
        (((ir >> 20) & 0x01) << 11) | (((ir >> 21) & 0x3FF) << 1), 21);  

    int32_t rs1_val = (int32_t)mini->regs[rs1];   
    int32_t rs2_val = (int32_t)mini->regs[rs2];
    mini->next_PC = mini->PC + 4;

    switch (opcode) {
    case 0x37:  
        mini->regs[rd] = imm_u;
        break;
    case 0x17:  
        mini->regs[rd] = mini->PC + imm_u;
        break;
    case 0x6F:  
        mini->regs[rd] = mini->PC + 4;
        mini->next_PC = mini->PC + imm_j;
        break;
    case 0x67:  
        if (funct3 != 0) {
            fprintf(stderr, "Invalid JALR funct3\n");
            mini->halt = 1;
            break;
        }
        mini->regs[rd] = mini->PC + 4;
        mini->next_PC = (mini->regs[rs1] + imm_i) & ~1;
        break;
    case 0x63: 
    {
        int branch_taken = 0;
        switch (funct3) {
        case 0x0: branch_taken = (mini->regs[rs1] == mini->regs[rs2]); break;
        case 0x1: branch_taken = (mini->regs[rs1] != mini->regs[rs2]); break;
        case 0x4: branch_taken = (rs1_val < rs2_val); break;
        case 0x5: branch_taken = (rs1_val >= rs2_val); break;
        case 0x6: branch_taken = (mini->regs[rs1] < mini->regs[rs2]); break;
        case 0x7: branch_taken = (mini->regs[rs1] >= mini->regs[rs2]); break;
        default:
            fprintf(stderr, "Invalid Branch funct3: %d\n", funct3);
            mini->halt = 1;
        }
        if (branch_taken) mini->next_PC = mini->PC + imm_b;
        break;
    }
    case 0x03:  
    {
        uint32_t addr = mini->regs[rs1] + imm_i;
        uint32_t value = 0;
        int32_t signed_value = 0;

        switch (funct3) {
        case 0x0:
            if (platform_read(mini->platform, ACCESS_BYTE, addr, &value) != 0) { mini->halt = 1; break; }
            signed_value = sign_extend(value & 0xFF, 8);
            mini->regs[rd] = (uint32_t)signed_value;
            break;
        case 0x1:
            if (platform_read(mini->platform, ACCESS_HALF, addr, &value) != 0) { mini->halt = 1; break; }
            signed_value = sign_extend(value & 0xFFFF, 16);
            mini->regs[rd] = (uint32_t)signed_value;
            break;
        case 0x2:
            if (platform_read(mini->platform, ACCESS_WORD, addr, &value) != 0) { mini->halt = 1; break; }
            mini->regs[rd] = value;
            break;
        case 0x4:
            if (platform_read(mini->platform, ACCESS_BYTE, addr, &value) != 0) { mini->halt = 1; break; }
            mini->regs[rd] = value & 0xFF;
            break;
        case 0x5:
            if (platform_read(mini->platform, ACCESS_HALF, addr, &value) != 0) { mini->halt = 1; break; }
            mini->regs[rd] = value & 0xFFFF;
            break;
        default:
            fprintf(stderr, "Error:Invalid Load funct3: %d\n", funct3);
            mini->halt = 1;
        }
        break;
    }
    case 0x23:  
    {
        uint32_t addr = mini->regs[rs1] + imm_s;
        switch (funct3) {
        case 0x0: if (platform_write(mini->platform, ACCESS_BYTE, addr, mini->regs[rs2]) != 0) mini->halt = 1; break;
        case 0x1: if (platform_write(mini->platform, ACCESS_HALF, addr, mini->regs[rs2]) != 0) mini->halt = 1; break;
        case 0x2: if (platform_write(mini->platform, ACCESS_WORD, addr, mini->regs[rs2]) != 0) mini->halt = 1; break;
        default:
            fprintf(stderr, "Invalid Store funct3: %d\n", funct3);
            mini->halt = 1;
        }
        break;
    }
    case 0x13:  
        switch (funct3) {
        case 0x0: mini->regs[rd] = mini->regs[rs1] + imm_i; break;
        case 0x2: mini->regs[rd] = (rs1_val < imm_i) ? 1 : 0; break;
        case 0x3: mini->regs[rd] = (mini->regs[rs1] < (uint32_t)imm_i) ? 1 : 0; break;
        case 0x4: mini->regs[rd] = mini->regs[rs1] ^ imm_i; break;
        case 0x6: mini->regs[rd] = mini->regs[rs1] | imm_i; break;
        case 0x7: mini->regs[rd] = mini->regs[rs1] & imm_i; break;
        case 0x1: mini->regs[rd] = mini->regs[rs1] << (imm_i & 0x1F); break;
        case 0x5: mini->regs[rd] = ((ir >> 30) & 0x01) ? (rs1_val >> (imm_i & 0x1F)) : (mini->regs[rs1] >> (imm_i & 0x1F)); break;
        default: fprintf(stderr, "Invalid Arithmetic Immediate funct3: %d\n", funct3); mini->halt = 1;
        }
        break;
    case 0x33:  
        switch (funct3) {
        case 0x0: 
        if (funct7 == 0x00) mini->regs[rd] = mini->regs[rs1] + mini->regs[rs2]; else if (funct7 == 0x20) mini->regs[rd] = mini->regs[rs1] - mini->regs[rs2]; 
        else if (funct7 == 0x01) mini->regs[rd] = mini->regs[rs1] * mini->regs[rs2]; else { fprintf(stderr, "Invalid funct7 for ADD/SUB/MUL: %d\n", funct7); mini->halt = 1; } break;
        case 0x1: 
        if (funct7 == 0x00) mini->regs[rd] = mini->regs[rs1] << (mini->regs[rs2] & 0x1F); else if (funct7 == 0x01) mini->regs[rd] = (uint32_t)(((int64_t)rs1_val * (int64_t)rs2_val) >> 32); 
        else { fprintf(stderr, "Invalid funct7 for SLL/MULH: %d\n", funct7); mini->halt = 1; }
        break;
        case 0x2: 
        if (funct7 == 0x00) mini->regs[rd] = (rs1_val < rs2_val) ? 1 : 0; 
        else if (funct7 == 0x01) mini->regs[rd] = (uint32_t)(((int64_t)rs1_val * (uint64_t)mini->regs[rs2]) >> 32); 
        else { fprintf(stderr, "Invalid funct7 for SLT/MULHSU: %d\n", funct7); mini->halt = 1; } 
        break;
        case 0x3: 
        if (funct7 == 0x00) mini->regs[rd] = (mini->regs[rs1] < mini->regs[rs2]) ? 1 : 0; 
        else if (funct7 == 0x01) mini->regs[rd] = (uint32_t)(((uint64_t)mini->regs[rs1] * (uint64_t)mini->regs[rs2]) >> 32); 
        else { fprintf(stderr, "Invalid funct7 for SLTU/MULHU: %d\n", funct7); mini->halt = 1; } 
        break;
        case 0x4:
        if (funct7 == 0x00) mini->regs[rd] = mini->regs[rs1] ^ mini->regs[rs2]; 
        
        else if (funct7 == 0x01) { if (rs2_val == 0) mini->regs[rd] = 0xFFFFFFFF; 
        else if (rs1_val == INT32_MIN && rs2_val == -1) mini->regs[rd] = (uint32_t)INT32_MIN; 
        else mini->regs[rd] = (uint32_t)(rs1_val / rs2_val); } else { fprintf(stderr, "Invalid funct7 for XOR/DIV: %d\n", funct7); mini->halt = 1; } 
        break;
        case 0x5: 
        if (funct7 == 0x00) mini->regs[rd] = mini->regs[rs1] >> (mini->regs[rs2] & 0x1F); else if (funct7 == 0x20) mini->regs[rd] = (uint32_t)(rs1_val >> (mini->regs[rs2] & 0x1F));
        else if (funct7 == 0x01) { if (mini->regs[rs2] == 0) mini->regs[rd] = 0xFFFFFFFF; 
        else mini->regs[rd] = mini->regs[rs1] / mini->regs[rs2]; } 
        else { fprintf(stderr, "Invalid funct7 for SRL/SRA/DIVU: %d\n", funct7); mini->halt = 1; } 
        break;
        case 0x6: 
        if (funct7 == 0x00) mini->regs[rd] = mini->regs[rs1] | mini->regs[rs2]; 
        else if (funct7 == 0x01) { if (rs2_val == 0) mini->regs[rd] = mini->regs[rs1]; 
        else if (rs1_val == INT32_MIN && rs2_val == -1) mini->regs[rd] = 0;
        else mini->regs[rd] = (uint32_t)(rs1_val % rs2_val); } else { fprintf(stderr, "Invalid funct7 for OR/REM: %d\n", funct7); mini->halt = 1; }
        break;
        case 0x7: 
        if (funct7 == 0x00) mini->regs[rd] = mini->regs[rs1] & mini->regs[rs2]; 
        else if (funct7 == 0x01) { if (mini->regs[rs2] == 0) mini->regs[rd] = mini->regs[rs1]; 
        else mini->regs[rd] = mini->regs[rs1] % mini->regs[rs2]; } 
        else { fprintf(stderr, "Invalid funct7 for AND/REMU: %d\n", funct7); mini->halt = 1; } 
        break;
        default: fprintf(stderr, "Error: Invalid Arithmetic Register funct3: %d\n", funct3); mini->halt = 1;
        }
        break;
        
    default:
        fprintf(stderr, " Unknown opcode 0x%02x (IR: 0x%08x)\n", opcode, ir);
        mini->halt = 1;
    }

    mini->regs[0] = 0;
    mini->PC = mini->next_PC;
}

void minirisc_run(minirisc_t *mini)
{
    while (!mini->halt) {
        minirisc_fetch(mini);
        minirisc_decode_and_execute(mini);
    }
}

