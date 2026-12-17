module signed_literals;
  int values[-1:15];
  initial begin
    values = '{4'shF: 1, 4'hF: 2, default: 0};
    values = '{4'shF: 1, -1: 2, default: 0}; // expect-error at columns 26
  end
endmodule
