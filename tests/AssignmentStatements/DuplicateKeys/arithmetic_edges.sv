module arithmetic_edges;
  int values[-16:31];
  int keys64[bit [63:0]];
  int keys65[bit [64:0]];

  initial begin
    values = '{(-2) ** 3: 1, -8: 2, default: 0}; // expect-error at columns 30
    values = '{4'd2 ** 3'd4: 1, 0: 2, default: 0}; // expect-error at columns 33
    values = '{4'd2 ** 3'd4: 1, 16: 2, default: 0};
    values = '{4'd9 * 4'd2: 1, 2: 2, default: 0}; // expect-error at columns 32
    values = '{(-7) / 3: 1, -2: 2, default: 0}; // expect-error at columns 29
    values = '{4'sh8 >>> 2: 1, -2: 2, default: 0}; // expect-error at columns 32
    values = '{4'sh8 >> 2: 1, 2: 2, default: 0}; // expect-error at columns 31

    // The 65-bit index exceeds the limit for numeric evaluation.
    keys64 = '{(2 + 1): 10, 3: 20}; // expect-error at columns 29
    keys65 = '{(2 + 1): 10, 3: 20};
  end
endmodule
