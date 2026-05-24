import sys
import re

class NanoCompiler:
    def __init__(self):
        self.opcodes = {
            'HALT': 0x00,
            'LI':   0x01,
            'LW':   0x02,
            'SW':   0x03,
            'ADD':  0x04,
            'SUB':  0x05,
            'JMP':  0x06,
            'JZ':   0x07
        }
        self.labels = {}
        self.binary = bytearray()

    def parse_number(self, val_str):
        """Converts hex (0x1234) or decimal strings to integers."""
        val_str = val_str.strip('[] ,')
        if val_str.lower().startswith('0x'):
            return int(val_str, 16)
        return int(val_str)

    def parse_register(self, reg_str):
        """Extracts register index from strings like 'r1', 'R5', or 'r12'."""
        reg_str = reg_str.strip(' ,').lower()
        if not reg_str.startswith('r'):
            raise ValueError(f"Invalid register identifier: {reg_str}")
        reg_idx = int(reg_str[1:])
        if not (0 <= reg_idx <= 15):
            raise ValueError(f"Register index out of bounds (r0-r15): {reg_idx}")
        return reg_idx

    def clean_and_tokenize(self, source_code):
        """Removes comments and formats lines into clean tokens."""
        cleaned_lines = []
        for line in source_code.splitlines():
            # Strip comments starting with semicolon
            line = line.split(';')[0].strip()
            if not line:
                continue
            
            # Extract label if it exists at the start of a line
            if ':' in line and not line.startswith((' ', '\t')):
                label, _, rest = line.partition(':')
                cleaned_lines.append((label.strip(), True))
                line = rest.strip()
                if not line:
                    continue
            
            # Split tokens by space, comma, or brackets safely
            tokens = re.findall(r'[^\s,\[\]]+|\[[^\]]+\]', line)
            if tokens:
                cleaned_lines.append((tokens, False))
        return cleaned_lines

    def compile(self, source_code):
        tokens_and_labels = self.clean_and_tokenize(source_code)
        
        # --- PASS 1: Calculate Label Positions ---
        current_address = 0x0000
        instruction_sizes = [] # Track sizes of each instruction line
        
        for item, is_label in tokens_and_labels:
            if is_label:
                self.labels[item] = current_address
            else:
                mnemonic = item[0].upper()
                if mnemonic not in self.opcodes:
                    raise SyntaxError(f"Unknown instruction: {mnemonic}")
                
                # Dynamic size calculation based on instruction format
                if mnemonic == 'HALT':
                    size = 1
                elif mnemonic in ('ADD', 'SUB'):
                    size = 3
                elif mnemonic == 'JMP':
                    size = 3
                elif mnemonic in ('LI', 'LW', 'SW', 'JZ'):
                    size = 4
                
                instruction_sizes.append((item, size))
                current_address += size

        # --- PASS 2: Generate Bytecode ---
        self.binary = bytearray()
        
        for tokens, size in instruction_sizes:
            mnemonic = tokens[0].upper()
            opcode = self.opcodes[mnemonic]
            self.binary.append(opcode)
            
            try:
                if mnemonic == 'HALT':
                    pass
                
                elif mnemonic == 'LI':
                    # LI reg, immediate
                    reg = self.parse_register(tokens[1])
                    imm = self.parse_number(tokens[2])
                    self.binary.append(reg)
                    self.binary.append((imm >> 8) & 0xFF)
                    self.binary.append(imm & 0xFF)
                    
                elif mnemonic in ('LW', 'SW'):
                    # LW/SW reg, [address]
                    reg = self.parse_register(tokens[1])
                    addr = self.parse_number(tokens[2])
                    self.binary.append(reg)
                    self.binary.append((addr >> 8) & 0xFF)
                    self.binary.append(addr & 0xFF)
                    
                elif mnemonic in ('ADD', 'SUB'):
                    # ADD/SUB reg_dst, reg_src
                    reg_dst = self.parse_register(tokens[1])
                    reg_src = self.parse_register(tokens[2])
                    self.binary.append(reg_dst)
                    self.binary.append(reg_src)
                    
                elif mnemonic == 'JMP':
                    # JMP target (label or numeric address)
                    target = tokens[1]
                    addr = self.labels.get(target, None)
                    if addr is None:
                        addr = self.parse_number(target)
                    self.binary.append((addr >> 8) & 0xFF)
                    self.binary.append(addr & 0xFF)
                    
                elif mnemonic == 'JZ':
                    # JZ reg, target
                    reg = self.parse_register(tokens[1])
                    target = tokens[2]
                    addr = self.labels.get(target, None)
                    if addr is None:
                        addr = self.parse_number(target)
                    self.binary.append(reg)
                    self.binary.append((addr >> 8) & 0xFF)
                    self.binary.append(addr & 0xFF)
                    
            except IndexError:
                raise SyntaxError(f"Missing arguments for instruction: {mnemonic}")
                
        return self.binary

# Standard CLI execution wrapper
if __name__ == '__main__':
    if len(sys.argv) < 3:
        print("Usage: python compiler.py <source.asm> <output.bin>")
        sys.exit(1)
        
    with open(sys.argv[1], 'r') as f:
        src = f.read()
        
    compiler = NanoCompiler()
    try:
        bytecode = compiler.compile(src)
        with open(sys.argv[2], 'wb') as f_out:
            f_out.write(bytecode)
        print(f"Compilation successful! Written {len(bytecode)} bytes to {sys.argv[2]}.")
    except Exception as e:
        print(f"Compilation Error: {e}")
        sys.exit(1)