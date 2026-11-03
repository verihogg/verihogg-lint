module nested(input bit clk, input int d);
  int q, y;
  always_ff @(posedge clk) begin
    if (d <= 3) begin
      q = d; // error
    end else begin
      case (d)
        4: q = 1; // error
        default: for (int i = 0; i < 2; i++) begin
          q = i; // error
        end
      endcase
    end
  end
  always_comb begin
    repeat (2) begin
      y <= d; // error
    end
    y <= 0; y <= 1; // two errors
  end
endmodule
