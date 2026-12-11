module nested(input bit clk, input int d);
  int q, y;
  always_ff @(posedge clk) begin
    if (d <= 3) begin
      q = d; // expect-error at columns 7
    end else begin
      case (d)
        4: q = 1; // expect-error at columns 12
        default: for (int i = 0; i < 2; i++) begin
          q = i; // expect-error at columns 11
        end
      endcase
    end
  end
  always_comb begin
    repeat (2) begin
      y <= d; // expect-error at columns 7
    end
    y <= 0; y <= 1; // expect-error at columns 5, 13
  end
endmodule
