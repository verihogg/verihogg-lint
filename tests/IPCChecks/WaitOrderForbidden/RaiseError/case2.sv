module m;
  event a;
  event b;
  task t;
    wait_order(a, b);
  endtask
endmodule
