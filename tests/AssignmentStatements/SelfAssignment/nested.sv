module nested;
  int a, b;
  initial begin
    if (a <= b) begin
      a = a; // expect-error at columns 7
    end else begin
      case (b)
        0: b <= b; // expect-error at columns 12
        default: for (int i = 0; i < 2; i++) begin
          a = a; // expect-error at columns 11
        end
      endcase
    end
    a = a; b = b; // expect-error at columns 5, 12
  end
endmodule
