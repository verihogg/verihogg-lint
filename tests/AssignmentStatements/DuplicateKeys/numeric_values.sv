module numeric_values;
  localparam int SIGNED_INT = 4'shF;
  localparam logic signed [3:0] SIGNED_VECTOR = 4'shF;
  localparam int I = 1;
  localparam int J = I + 1;
  int values[-1:15];
  initial begin
    values = '{SIGNED_INT: 0, 15: 1, default: 0};
    values = '{SIGNED_VECTOR: 0, -1: 1, default: 0}; // expect-error at columns 34
    values = '{-1: 0, SIGNED_INT: 1, default: 0}; // expect-error at columns 23
    values = '{4'sd1 + 1: 0, 2: 1, default: 0}; // expect-error at columns 30
    values = '{-4'shF: 0, 1: 1, default: 0}; // expect-error at columns 27
    values = '{2'h5: 0, 1: 1, default: 0}; // expect-error at columns 25
    values = '{I + 1: 0, 2: 1, default: 0}; // expect-error at columns 26
    values = '{(I + J) - 1: 0, 2: 1, default: 0}; // expect-error at columns 32
    values = '{I + J: 0, 2: 1, default: 0};
    values = '{2 * J: 0, 4: 1, default: 0}; // expect-error at columns 26
    values = '{2 * J: 0, 5: 1, default: 0};
    values = '{6 / J: 0, 3: 1, default: 0}; // expect-error at columns 26
    values = '{(-7) % 3: 0, -1: 1, default: 0}; // expect-error at columns 29
    values = '{1 << J: 0, 4: 1, default: 0}; // expect-error at columns 27
    values = '{6 & 3: 0, 2: 1, default: 0}; // expect-error at columns 26
  end
endmodule
