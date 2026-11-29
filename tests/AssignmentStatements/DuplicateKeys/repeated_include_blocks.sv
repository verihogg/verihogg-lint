module repeated_include_blocks;
  initial begin : narrow
    int values[bit [1:0]];
`include "shared_block_keys.svh"
  end
  initial begin : wide
    int values[bit [3:0]];
`include "shared_block_keys.svh"
  end
endmodule
