module nested;
  integer value;
  function void update(input bit enabled);
    begin
      if (enabled) begin
        begin
          value <= 1;
        end
      end else begin
        for (int index = 0; index < 2; index++) begin
          value <= index;
        end
      end
    end
  endfunction
endmodule
