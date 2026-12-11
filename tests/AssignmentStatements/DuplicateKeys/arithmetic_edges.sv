module arithmetic_edges;
  int values[-16:31];
  initial begin
    values = '{2 ** 3: 1, 8: 2, default: 0}; // expect-error at columns 27
    values = '{2 ** 3: 1, 9: 2, default: 0};
    values = '{(-2) ** 3: 1, -8: 2, default: 0}; // expect-error at columns 30
    values = '{4'd2 ** 3'd4: 1, 0: 2, default: 0}; // expect-error at columns 33
    values = '{4'd2 ** 3'd4: 1, 16: 2, default: 0};
    values = '{(-1) ** (-3): 1, -1: 2, default: 0}; // expect-error at columns 33
    values = '{2 ** (-1): 1, 0: 2, default: 0}; // expect-error at columns 30
    values = '{0 ** (-1): 1, 0: 2, default: 0};
    values = '{(2'd3 + 2'd1) + 0: 1, 4: 2, default: 0}; // expect-error at columns 38
    values = '{2'd0 - 2'd1: 1, 3: 2, default: 0}; // expect-error at columns 32
    values = '{4'd9 * 4'd2: 1, 2: 2, default: 0}; // expect-error at columns 32
    values = '{(-7) / 3: 1, -2: 2, default: 0}; // expect-error at columns 29
    values = '{(-7) % 3: 1, -1: 2, default: 0}; // expect-error at columns 29
    values = '{4'sh8 >>> 2: 1, -2: 2, default: 0}; // expect-error at columns 32
    values = '{4'sh8 >> 2: 1, 2: 2, default: 0}; // expect-error at columns 31
    values = '{4'hA ^ 4'h3: 1, 9: 2, default: 0}; // expect-error at columns 32
    values = '{2'bx1 + 1: 1, 2: 2, default: 0};
  end
endmodule
