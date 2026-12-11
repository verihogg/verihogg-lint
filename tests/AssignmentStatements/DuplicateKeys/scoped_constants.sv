module scoped_constants #(parameter int P = 1);
  localparam int I = 2;
  localparam bit [-2:-3] REVERSED = 2'b10;
  localparam bit [0:1] ASCENDING = 2'b10;
  int values[4];
  int matrix[2][4];
  initial begin
    values = '{I[1]: 10, 1: 20, default: 0}; // expect-error at columns 26
    values = '{I[0]: 10, 1: 20, default: 0};
    values = '{REVERSED[-2]: 10, 1: 20, default: 0}; // expect-error at columns 34
    values = '{ASCENDING[0]: 10, 1: 20, default: 0}; // expect-error at columns 34
    values = '{ASCENDING[1]: 10, 1: 20, default: 0};
    begin : inner
      localparam int I = 1;
      localparam int J = I + 1;
      values = '{I: 10, 1: 20, default: 0}; // expect-error at columns 25
      values = '{I: 10, 2: 20, default: 0};
      matrix = '{0: '{J: 10, 2: 20, default: 0}, default: '{default: 0}}; // expect-error at columns 30
    end
    begin : parameter_dependent
      localparam int I = P;
      values = '{I: 10, 2: 20, default: 0};
    end
    begin : shadowed_by_type
      typedef int I;
      int indexed[bit [1:0]];
      indexed = '{I: 10, 2: 20};
    end
  end
endmodule
