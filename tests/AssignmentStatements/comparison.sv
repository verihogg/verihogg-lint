module comparison;
  integer value;
  function bit compare(input int left, right);
    value = (left <= right);
    if (left <= right) begin
      value = 1;
    end
    return left <= right;
  endfunction
endmodule
