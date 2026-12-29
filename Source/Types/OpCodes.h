#pragma once

#include <cstdint>
#include <string_view>

#include "Enums/AddressingMode.h"

class Cpu;

/**
 * Represents a single opcode supported by the 6502
 */
struct OpCode
{
    /**
     * Assembly code representation of this opcode.
     */
    std::string_view AssemblyCodeString = "";

    /**
    * The size of this opcode. This value is used to increment the program counter when the opcode executes.
    * Some opcodes may increment by more than this value and jump or branch instructions will set the program counter directly.
    */
    uint8_t Size = 0;

    /**
     * The number of cycles this opcode takes. This will be used to calculate the correct timing for the CPU.
     * Some opcodes may take longer than this (e.g. if they crossed a page boundry or took a branch)
     */
    uint8_t CycleCount = 0;

    /**
     * The addressing mode used by this opcode. This will be used to retrieve the correct value from RAM for the CPU to operate on.
     */
    EAddressingMode AddressingMode;

    /**
     * Returns the assembly code string representation of this opcode.
     */
    std::string_view ToString() const
    {
        return AssemblyCodeString;
    }
};

/**
 * Represents an instruction that the emulator can execute.
 * An instruction is a combination of opcodes and a function pointer to the function that will execute this opcode.
 */
struct Instruction
{
    /**
     * The opcode for this instruction.
     */
    OpCode Code;

    /**
     * Function pointer to the function that will execute this instruction.
     */
    uint8_t(Cpu::* PFN_OpCodeHandlerFunction)(const OpCode&) = nullptr;
};

/// 
/// Load Accumulator
/// 

inline constexpr OpCode LDA_Immediate = { "LDA", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode LDA_ZeroPage  = { "LDA", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode LDA_ZeroPageX = { "LDA", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode LDA_Absolute  = { "LDA", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode LDA_AbsoluteX = { "LDA", 3, 4, EAddressingMode::AbsoluteX };
inline constexpr OpCode LDA_AbsoluteY = { "LDA", 3, 4, EAddressingMode::AbsoluteY };
inline constexpr OpCode LDA_IndirectX = { "LDA", 2, 6, EAddressingMode::IndirectX };
inline constexpr OpCode LDA_IndirectY = { "LDA", 2, 5, EAddressingMode::IndirectY };

/// 
/// Load X Register
/// 

inline constexpr OpCode LDX_Immediate = { "LDX", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode LDX_ZeroPage  = { "LDX", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode LDX_ZeroPageY = { "LDX", 2, 4, EAddressingMode::ZeroPageY };
inline constexpr OpCode LDX_Absolute  = { "LDX", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode LDX_AbsoluteY = { "LDX", 3, 4, EAddressingMode::AbsoluteY };

/// 
/// Load Y Register
/// 

inline constexpr OpCode LDY_Immediate = { "LDY", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode LDY_ZeroPage  = { "LDY", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode LDY_ZeroPageX = { "LDY", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode LDY_Absolute  = { "LDY", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode LDY_AbsoluteX = { "LDY", 3, 4, EAddressingMode::AbsoluteX };

/// 
/// Store Accumulator
/// 

inline constexpr OpCode STA_ZeroPage  = { "STA", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode STA_ZeroPageX = { "STA", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode STA_Absolute  = { "STA", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode STA_AbsoluteX = { "STA", 3, 5, EAddressingMode::AbsoluteX };
inline constexpr OpCode STA_AbsoluteY = { "STA", 3, 5, EAddressingMode::AbsoluteY };
inline constexpr OpCode STA_IndirectX = { "STA", 2, 6, EAddressingMode::IndirectX };
inline constexpr OpCode STA_IndirectY = { "STA", 2, 6, EAddressingMode::IndirectY };

/// 
/// Store X Register
/// 

inline constexpr OpCode STX_ZeroPage  = { "STX", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode STX_ZeroPageY = { "STX", 2, 4, EAddressingMode::ZeroPageY };
inline constexpr OpCode STX_Absolute  = { "STX", 3, 4, EAddressingMode::Absolute  };

/// 
/// Store Y Register
/// 

inline constexpr OpCode STY_ZeroPage  = { "STY", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode STY_ZeroPageX = { "STY", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode STY_Absolute  = { "STY", 3, 4, EAddressingMode::Absolute  };

///
/// Transfer Register
///

inline constexpr OpCode TAX_Implied = { "TAX", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode TAY_Implied = { "TAY", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode TXA_Implied = { "TXA", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode TYA_Implied = { "TYA", 1, 2, EAddressingMode::Implied };

///
/// Stack Operations
///

inline constexpr OpCode TSX_Implied = { "TSX", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode TXS_Implied = { "TXS", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode PHA_Implied = { "PHA", 1, 3, EAddressingMode::Implied };
inline constexpr OpCode PHP_Implied = { "PHP", 1, 3, EAddressingMode::Implied };
inline constexpr OpCode PLA_Implied = { "PLA", 1, 4, EAddressingMode::Implied };
inline constexpr OpCode PLP_Implied = { "PLP", 1, 4, EAddressingMode::Implied };

///
/// Logical AND
///

inline constexpr OpCode AND_Immediate = { "AND", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode AND_ZeroPage  = { "AND", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode AND_ZeroPageX = { "AND", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode AND_Absolute  = { "AND", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode AND_AbsoluteX = { "AND", 3, 4, EAddressingMode::AbsoluteX };
inline constexpr OpCode AND_AbsoluteY = { "AND", 3, 4, EAddressingMode::AbsoluteY };
inline constexpr OpCode AND_IndirectX = { "AND", 2, 6, EAddressingMode::IndirectX };
inline constexpr OpCode AND_IndirectY = { "AND", 2, 5, EAddressingMode::IndirectY };

///
/// Logical EOR (Exclusive OR)
///

inline constexpr OpCode EOR_Immediate = { "EOR", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode EOR_ZeroPage  = { "EOR", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode EOR_ZeroPageX = { "EOR", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode EOR_Absolute  = { "EOR", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode EOR_AbsoluteX = { "EOR", 3, 4, EAddressingMode::AbsoluteX };
inline constexpr OpCode EOR_AbsoluteY = { "EOR", 3, 4, EAddressingMode::AbsoluteY };
inline constexpr OpCode EOR_IndirectX = { "EOR", 2, 6, EAddressingMode::IndirectX };
inline constexpr OpCode EOR_IndirectY = { "EOR", 2, 5, EAddressingMode::IndirectY };

///
/// Logical ORA (Inclusive OR)
///

inline constexpr OpCode ORA_Immediate = { "ORA", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode ORA_ZeroPage  = { "ORA", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode ORA_ZeroPageX = { "ORA", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode ORA_Absolute  = { "ORA", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode ORA_AbsoluteX = { "ORA", 3, 4, EAddressingMode::AbsoluteX };
inline constexpr OpCode ORA_AbsoluteY = { "ORA", 3, 4, EAddressingMode::AbsoluteY };
inline constexpr OpCode ORA_IndirectX = { "ORA", 2, 6, EAddressingMode::IndirectX };
inline constexpr OpCode ORA_IndirectY = { "ORA", 2, 5, EAddressingMode::IndirectY };

///
/// Bit Test 
///

inline constexpr OpCode BIT_ZeroPage = { "BIT", 2, 3, EAddressingMode::ZeroPage };
inline constexpr OpCode BIT_Absolute = { "BIT", 3, 4, EAddressingMode::Absolute };

///
/// Add With Carry 
///

inline constexpr OpCode ADC_Immediate = { "ADC", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode ADC_ZeroPage  = { "ADC", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode ADC_ZeroPageX = { "ADC", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode ADC_Absolute  = { "ADC", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode ADC_AbsoluteX = { "ADC", 3, 4, EAddressingMode::AbsoluteX };
inline constexpr OpCode ADC_AbsoluteY = { "ADC", 3, 4, EAddressingMode::AbsoluteY };
inline constexpr OpCode ADC_IndirectX = { "ADC", 2, 6, EAddressingMode::IndirectX };
inline constexpr OpCode ADC_IndirectY = { "ADC", 2, 5, EAddressingMode::IndirectY };

///                                
/// Subtract With Carry            
///                                

inline constexpr OpCode SBC_Immediate = { "SBC", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode SBC_ZeroPage  = { "SBC", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode SBC_ZeroPageX = { "SBC", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode SBC_Absolute  = { "SBC", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode SBC_AbsoluteX = { "SBC", 3, 4, EAddressingMode::AbsoluteX };
inline constexpr OpCode SBC_AbsoluteY = { "SBC", 3, 4, EAddressingMode::AbsoluteY };
inline constexpr OpCode SBC_IndirectX = { "SBC", 2, 6, EAddressingMode::IndirectX };
inline constexpr OpCode SBC_IndirectY = { "SBC", 2, 5, EAddressingMode::IndirectY };

///                                
/// Compare                        
///                                

inline constexpr OpCode CMP_Immediate = { "CMP", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode CMP_ZeroPage  = { "CMP", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode CMP_ZeroPageX = { "CMP", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode CMP_Absolute  = { "CMP", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode CMP_AbsoluteX = { "CMP", 3, 4, EAddressingMode::AbsoluteX };
inline constexpr OpCode CMP_AbsoluteY = { "CMP", 3, 4, EAddressingMode::AbsoluteY };
inline constexpr OpCode CMP_IndirectX = { "CMP", 2, 6, EAddressingMode::IndirectX };
inline constexpr OpCode CMP_IndirectY = { "CMP", 2, 5, EAddressingMode::IndirectY };

///                                
/// Compare X Register             
///                                

inline constexpr OpCode CPX_Immediate = { "CPX", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode CPX_ZeroPage  = { "CPX", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode CPX_Absolute  = { "CPX", 3, 4, EAddressingMode::Absolute  };

///                                
/// Compare Y Register             
///                                

inline constexpr OpCode CPY_Immediate = { "CPY", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode CPY_ZeroPage  = { "CPY", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode CPY_Absolute  = { "CPY", 3, 4, EAddressingMode::Absolute  };

///                                
/// Increment Memory Location      
///                                

inline constexpr OpCode INC_ZeroPage  = { "INC", 2, 5, EAddressingMode::ZeroPage  };
inline constexpr OpCode INC_ZeroPageX = { "INC", 2, 6, EAddressingMode::ZeroPageX };
inline constexpr OpCode INC_Absolute  = { "INC", 3, 6, EAddressingMode::Absolute  };
inline constexpr OpCode INC_AbsoluteX = { "INC", 3, 7, EAddressingMode::AbsoluteX };

///
/// Increment Register
/// 

inline constexpr OpCode INX_Implied = { "INX", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode INY_Implied = { "INY", 1, 2, EAddressingMode::Implied };

///
/// Decrement Memory Location
///

inline constexpr OpCode DEC_ZeroPage  = { "DEC", 2, 5, EAddressingMode::ZeroPage  };
inline constexpr OpCode DEC_ZeroPageX = { "DEC", 2, 6, EAddressingMode::ZeroPageX };
inline constexpr OpCode DEC_Absolute  = { "DEC", 3, 6, EAddressingMode::Absolute  };
inline constexpr OpCode DEC_AbsoluteX = { "DEC", 3, 7, EAddressingMode::AbsoluteX };

///
/// Decrement Register
/// 

inline constexpr OpCode DEX_Implied = { "DEX", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode DEY_Implied = { "DEY", 1, 2, EAddressingMode::Implied };

///
/// Arithmetic Shift Left
///

inline constexpr OpCode ASL_Accumulator = { "ASL", 1, 2, EAddressingMode::Accumulator };
inline constexpr OpCode ASL_ZeroPage    = { "ASL", 2, 5, EAddressingMode::ZeroPage    };
inline constexpr OpCode ASL_ZeroPageX   = { "ASL", 2, 6, EAddressingMode::ZeroPageX   };
inline constexpr OpCode ASL_Absolute    = { "ASL", 3, 6, EAddressingMode::Absolute    };
inline constexpr OpCode ASL_AbsoluteX   = { "ASL", 3, 7, EAddressingMode::AbsoluteX   };

///
/// Logical Shift Right
///

inline constexpr OpCode LSR_Accumulator = { "LSR", 1, 2, EAddressingMode::Accumulator };
inline constexpr OpCode LSR_ZeroPage    = { "LSR", 2, 5, EAddressingMode::ZeroPage    };
inline constexpr OpCode LSR_ZeroPageX   = { "LSR", 2, 6, EAddressingMode::ZeroPageX   };
inline constexpr OpCode LSR_Absolute    = { "LSR", 3, 6, EAddressingMode::Absolute    };
inline constexpr OpCode LSR_AbsoluteX   = { "LSR", 3, 7, EAddressingMode::AbsoluteX   };

///
/// Rotate Left
///

inline constexpr OpCode ROL_Accumulator = { "ROL", 1, 2, EAddressingMode::Accumulator };
inline constexpr OpCode ROL_ZeroPage    = { "ROL", 2, 5, EAddressingMode::ZeroPage    };
inline constexpr OpCode ROL_ZeroPageX   = { "ROL", 2, 6, EAddressingMode::ZeroPageX   };
inline constexpr OpCode ROL_Absolute    = { "ROL", 3, 6, EAddressingMode::Absolute    };
inline constexpr OpCode ROL_AbsoluteX   = { "ROL", 3, 7, EAddressingMode::AbsoluteX   };

///
/// Rotate Right
///

inline constexpr OpCode ROR_Accumulator = { "ROR", 1, 2, EAddressingMode::Accumulator };
inline constexpr OpCode ROR_ZeroPage    = { "ROR", 2, 5, EAddressingMode::ZeroPage    };
inline constexpr OpCode ROR_ZeroPageX   = { "ROR", 2, 6, EAddressingMode::ZeroPageX   };
inline constexpr OpCode ROR_Absolute    = { "ROR", 3, 6, EAddressingMode::Absolute    };
inline constexpr OpCode ROR_AbsoluteX   = { "ROR", 3, 7, EAddressingMode::AbsoluteX   };

///
/// Jumps
/// 

inline constexpr OpCode JMP_Absolute = { "JMP", 3, 3, EAddressingMode::Absolute };
inline constexpr OpCode JMP_Indirect = { "JMP", 3, 5, EAddressingMode::Indirect };
inline constexpr OpCode JSR_Absolute = { "JSR", 3, 6, EAddressingMode::Absolute };
inline constexpr OpCode RTS_Implied  = { "RTS", 1, 6, EAddressingMode::Implied  };

///                               
/// Branches                      
///                               

inline constexpr OpCode BCC_Relative = { "BCC", 2, 2, EAddressingMode::Relative };
inline constexpr OpCode BCS_Relative = { "BCS", 2, 2, EAddressingMode::Relative };
inline constexpr OpCode BEQ_Relative = { "BEQ", 2, 2, EAddressingMode::Relative };
inline constexpr OpCode BMI_Relative = { "BMI", 2, 2, EAddressingMode::Relative };
inline constexpr OpCode BNE_Relative = { "BNE", 2, 2, EAddressingMode::Relative };
inline constexpr OpCode BPL_Relative = { "BPL", 2, 2, EAddressingMode::Relative };
inline constexpr OpCode BVC_Relative = { "BVC", 2, 2, EAddressingMode::Relative };
inline constexpr OpCode BVS_Relative = { "BVS", 2, 2, EAddressingMode::Relative };

///
/// Clear Status Flags
/// 

inline constexpr OpCode CLC_Implied = { "CLC", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode CLD_Implied = { "CLD", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode CLI_Implied = { "CLI", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode CLV_Implied = { "CLV", 1, 2, EAddressingMode::Implied };

///                              
/// Set Status Flags             
///                              

inline constexpr OpCode SEC_Implied = { "SEC", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode SED_Implied = { "SED", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode SEI_Implied = { "SEI", 1, 2, EAddressingMode::Implied };

///                              
/// System Functions             
///                              

inline constexpr OpCode BRK_Implied = { "BRK", 1, 7, EAddressingMode::Implied };
inline constexpr OpCode NOP_Implied = { "NOP", 1, 2, EAddressingMode::Implied };
inline constexpr OpCode RTI_Implied = { "RTI", 1, 6, EAddressingMode::Implied };

///
/// Illegal DCP
/// 

inline constexpr OpCode DCP_ZeroPage  = { "*DCP", 2, 5, EAddressingMode::ZeroPage  };
inline constexpr OpCode DCP_ZeroPageX = { "*DCP", 2, 6, EAddressingMode::ZeroPageX };
inline constexpr OpCode DCP_Absolute  = { "*DCP", 3, 6, EAddressingMode::Absolute  };
inline constexpr OpCode DCP_AbsoluteX = { "*DCP", 3, 7, EAddressingMode::AbsoluteX };
inline constexpr OpCode DCP_AbsoluteY = { "*DCP", 3, 7, EAddressingMode::AbsoluteY };
inline constexpr OpCode DCP_IndirectX = { "*DCP", 2, 8, EAddressingMode::IndirectX };
inline constexpr OpCode DCP_IndirectY = { "*DCP", 2, 8, EAddressingMode::IndirectY };

///
/// Illegal ISB/ISC
/// 

inline constexpr OpCode ISB_ZeroPage  = { "*ISB", 2, 5, EAddressingMode::ZeroPage  };
inline constexpr OpCode ISB_ZeroPageX = { "*ISB", 2, 6, EAddressingMode::ZeroPageX };
inline constexpr OpCode ISB_Absolute  = { "*ISB", 3, 6, EAddressingMode::Absolute  };
inline constexpr OpCode ISB_AbsoluteX = { "*ISB", 3, 7, EAddressingMode::AbsoluteX };
inline constexpr OpCode ISB_AbsoluteY = { "*ISB", 3, 7, EAddressingMode::AbsoluteY };
inline constexpr OpCode ISB_IndirectX = { "*ISB", 2, 8, EAddressingMode::IndirectX };
inline constexpr OpCode ISB_IndirectY = { "*ISB", 2, 8, EAddressingMode::IndirectY };

///
/// Illegal LAX
///

inline constexpr OpCode LAX_ZeroPage  = { "*LAX", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode LAX_ZeroPageY = { "*LAX", 2, 4, EAddressingMode::ZeroPageY };
inline constexpr OpCode LAX_Absolute  = { "*LAX", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode LAX_AbsoluteY = { "*LAX", 3, 4, EAddressingMode::AbsoluteY };
inline constexpr OpCode LAX_IndirectX = { "*LAX", 2, 6, EAddressingMode::IndirectX };
inline constexpr OpCode LAX_IndirectY = { "*LAX", 2, 5, EAddressingMode::IndirectY };

///
/// Illegal RLA
/// 

inline constexpr OpCode RLA_ZeroPage  = { "*RLA", 2, 5, EAddressingMode::ZeroPage  };
inline constexpr OpCode RLA_ZeroPageX = { "*RLA", 2, 6, EAddressingMode::ZeroPageX };
inline constexpr OpCode RLA_Absolute  = { "*RLA", 3, 6, EAddressingMode::Absolute  };
inline constexpr OpCode RLA_AbsoluteX = { "*RLA", 3, 7, EAddressingMode::AbsoluteX };
inline constexpr OpCode RLA_AbsoluteY = { "*RLA", 3, 7, EAddressingMode::AbsoluteY };
inline constexpr OpCode RLA_IndirectX = { "*RLA", 2, 8, EAddressingMode::IndirectX };
inline constexpr OpCode RLA_IndirectY = { "*RLA", 2, 8, EAddressingMode::IndirectY };

///
/// Illegal RRA
/// 

inline constexpr OpCode RRA_ZeroPage  = { "*RRA", 2, 5, EAddressingMode::ZeroPage  };
inline constexpr OpCode RRA_ZeroPageX = { "*RRA", 2, 6, EAddressingMode::ZeroPageX };
inline constexpr OpCode RRA_Absolute  = { "*RRA", 3, 6, EAddressingMode::Absolute  };
inline constexpr OpCode RRA_AbsoluteX = { "*RRA", 3, 7, EAddressingMode::AbsoluteX };
inline constexpr OpCode RRA_AbsoluteY = { "*RRA", 3, 7, EAddressingMode::AbsoluteY };
inline constexpr OpCode RRA_IndirectX = { "*RRA", 2, 8, EAddressingMode::IndirectX };
inline constexpr OpCode RRA_IndirectY = { "*RRA", 2, 8, EAddressingMode::IndirectY };

///
/// Illegal SAX
/// 

inline constexpr OpCode SAX_ZeroPage  = { "*SAX", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode SAX_ZeroPageY = { "*SAX", 2, 4, EAddressingMode::ZeroPageY };
inline constexpr OpCode SAX_Absolute  = { "*SAX", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode SAX_IndirectX = { "*SAX", 2, 6, EAddressingMode::IndirectX };

///
/// Illegal SLO
/// 

inline constexpr OpCode SLO_ZeroPage  = { "*SLO", 2, 5, EAddressingMode::ZeroPage  };
inline constexpr OpCode SLO_ZeroPageX = { "*SLO", 2, 6, EAddressingMode::ZeroPageX };
inline constexpr OpCode SLO_Absolute  = { "*SLO", 3, 6, EAddressingMode::Absolute  };
inline constexpr OpCode SLO_AbsoluteX = { "*SLO", 3, 7, EAddressingMode::AbsoluteX };
inline constexpr OpCode SLO_AbsoluteY = { "*SLO", 3, 7, EAddressingMode::AbsoluteY };
inline constexpr OpCode SLO_IndirectX = { "*SLO", 2, 8, EAddressingMode::IndirectX };
inline constexpr OpCode SLO_IndirectY = { "*SLO", 2, 8, EAddressingMode::IndirectY };

///
/// Illegal SRE
/// 

inline constexpr OpCode SRE_ZeroPage  = { "*SRE", 2, 5, EAddressingMode::ZeroPage  };
inline constexpr OpCode SRE_ZeroPageX = { "*SRE", 2, 6, EAddressingMode::ZeroPageX };
inline constexpr OpCode SRE_Absolute  = { "*SRE", 3, 6, EAddressingMode::Absolute  };
inline constexpr OpCode SRE_AbsoluteX = { "*SRE", 3, 7, EAddressingMode::AbsoluteX };
inline constexpr OpCode SRE_AbsoluteY = { "*SRE", 3, 7, EAddressingMode::AbsoluteY };
inline constexpr OpCode SRE_IndirectX = { "*SRE", 2, 8, EAddressingMode::IndirectX };
inline constexpr OpCode SRE_IndirectY = { "*SRE", 2, 8, EAddressingMode::IndirectY };

///
/// Illegal NOP
///

inline constexpr OpCode UNOP_Implied  = { "*NOP", 1, 2, EAddressingMode::Implied   };
inline constexpr OpCode NOP_Immediate = { "*NOP", 2, 2, EAddressingMode::Immediate };
inline constexpr OpCode NOP_ZeroPage  = { "*NOP", 2, 3, EAddressingMode::ZeroPage  };
inline constexpr OpCode NOP_ZeroPageX = { "*NOP", 2, 4, EAddressingMode::ZeroPageX };
inline constexpr OpCode NOP_Absolute  = { "*NOP", 3, 4, EAddressingMode::Absolute  };
inline constexpr OpCode NOP_AbsoluteX = { "*NOP", 3, 4, EAddressingMode::AbsoluteX };

///
/// Illegal SBC (aka 'USBC')
/// 
inline constexpr OpCode USBC_Immediate = { "*SBC", 2, 2, EAddressingMode::Immediate };

///
/// Unimplemented opcodes
///

inline constexpr OpCode OP_NotImplemented = { "???", 1, 2, EAddressingMode::Implied };