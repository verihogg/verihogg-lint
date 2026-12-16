module uvm_filter_context;
  int a[4];
  initial begin
    // A constant from the filtered package is unavailable to the rule.
    a = '{uvm_pkg::K:10, 1:20, default:0};
    a = '{1:10, 1:20, default:0};
  end
endmodule
