module named_keys;
  typedef int element_t;
  localparam int INDEX = 1;
  int typed[2], values[2];
  int associative[string];

  typedef bit [31:0] addr_t;
  localparam addr_t CTRL_ADDR = 32'h4000_0000;
  localparam addr_t STATUS_ADDR = CTRL_ADDR + 4;
  int unsigned expected_reset[addr_t];
  initial begin
    typed = '{element_t: 0, element_t: 1}; // expect-error at columns 29
    values = '{INDEX: 0, INDEX: 1, default: 0}; // expect-error at columns 26
    associative = '{"first": 0, "first": 1, "second": 2}; // expect-error at columns 33
    expected_reset = '{(CTRL_ADDR + 4): 1, STATUS_ADDR: 0}; // expect-error at columns 44
    expected_reset = '{CTRL_ADDR: 1, STATUS_ADDR: 0};
  end
endmodule
