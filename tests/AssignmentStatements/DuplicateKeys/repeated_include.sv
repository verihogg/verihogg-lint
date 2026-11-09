module narrow_include;
  int values[bit [1:0]];
  `include "shared_keys.svh"
endmodule

module wide_include;
  int values[bit [3:0]];
  `include "shared_keys.svh"
endmodule
