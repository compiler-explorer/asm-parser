m.o:	file format wasm

Disassembly of section CODE:

00000000 <CODE>:
        # 2 functions in section.

00000001 <__original_main>:
        .local i32
       5: 23 80 80 80 80 00    	global.get	0
       b: 41 10        	i32.const	16
       d: 6b           	i32.sub
       e: 22 00        	local.tee	0
      10: 41 2a        	i32.const	42
      12: 36 02 0c     	i32.store	12
      15: 20 00        	local.get	0
      17: 28 02 0c     	i32.load	12
      1a: 0b           	end

0000001b <main>:

      1d: 10 80 80 80 80 00    	call	0
      23: 0b           	end
