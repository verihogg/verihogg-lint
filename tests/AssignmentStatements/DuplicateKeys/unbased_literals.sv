module unbased_literals;
  int fixed_values[4];
  int indexed[bit [1:0]];
  localparam logic [1:0] FILL = '1;
  initial begin
    fixed_values = '{'0: 10, 0: 20, default: 0}; // expect-error at columns 30
    fixed_values = '{1: 10, '1: 20, default: 0}; // expect-error at columns 29
    fixed_values = '{'1: 10, 3: 20, default: 0};
    indexed = '{'1: 10, 3: 20}; // expect-error at columns 25
    indexed = '{'1: 10, 1: 20};
    indexed = '{'0: 10, 1: 20};
    indexed = '{FILL: 10, '1: 20}; // expect-error at columns 27
    indexed = '{('1 & 2'b10): 10, 2: 20}; // expect-error at columns 35
  end
  localparam int SIZE = 4;
  int named_size[SIZE];
  initial named_size = '{'1: 10, 1: 20, default: 0}; // expect-error at columns 34
endmodule
