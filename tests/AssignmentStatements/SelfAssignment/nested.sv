module nested;
  int a, b;
  initial begin
    if (a <= b) begin
      a = a;
    end else begin
      case (b)
        0: b <= b;
        default: for (int i = 0; i < 2; i++) begin
          a = a;
        end
      endcase
    end
    a = a; b = b;
  end
endmodule
