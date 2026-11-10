module anonymous_include_second;
  initial begin
    int values[bit [3:0]];
`include "anonymous_keys.svh"
  end
  initial begin
    int values[bit [1:0]];
`include "anonymous_keys.svh"
  end
endmodule
