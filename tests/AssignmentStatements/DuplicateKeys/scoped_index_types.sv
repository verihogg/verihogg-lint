module scoped_index_types;
  typedef bit [3:0] Wide;
  typedef bit [1:0] Narrow;
  typedef bit [-1:-2] NegativeBounds;
  localparam int I = 1;
  int fixed_values[8];
  int module_values[Narrow];
  int negative_values[NegativeBounds];
  initial begin
    fixed_values = '{I: 10, 1: 20, default: 0}; // expect-error at columns 29
    module_values = '{I: 10, 5: 20}; // expect-error at columns 30
    negative_values = '{1: 10, 5: 20}; // expect-error at columns 32
    negative_values = '{1: 10, 6: 20};
  end
  initial begin : narrower
    typedef bit signed [1:0] Wide;
    typedef Wide Alias;
    localparam int J = I + 0;
    int values[Alias];
    values = '{-1: 10, 3: 20}; // expect-error at columns 24
    values = '{-1: 10, 2: 20};
    values = '{J: 10, 5: 20}; // expect-error at columns 23
  end
  initial begin : wider
    typedef bit [3:0] Narrow;
    int values[Narrow];
    values = '{1: 10, 5: 20};
  end
  initial begin : fixed_size
    localparam int Narrow = 8;
    int values[Narrow];
    values = '{1: 10, 5: 20, default: 0};
  end
endmodule
