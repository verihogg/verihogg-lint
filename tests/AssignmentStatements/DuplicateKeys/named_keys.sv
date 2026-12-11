module named_keys;
  typedef int element_t;
  localparam int INDEX = 1;
  int typed[2], values[2];
  int associative[string];
  initial begin
    typed = '{element_t: 0, element_t: 1}; // expect-error at columns 29
    values = '{INDEX: 0, INDEX: 1, default: 0}; // expect-error at columns 26
    associative = '{"first": 0, "first": 1, "second": 2}; // expect-error at columns 33
  end
endmodule
