#include "list.h"

UpgradeDescription UPGRADES[] = {
    { .title = L"Parking attractiveness",
      .description = L"Buy ads to attract more new customers",
      .max_level = 10,
      .price = 1000.0,
      .modifiers = { .attractiveness = 0.1 } },
    { .title = L"Improve barrier efficiency",
      .description = L"Invest in better barrier equipment, to allow cars to enter and leave "
                     L"faster, reducing congestions, and improving satisfaction",
      .max_level = 5,
      .price = 1000.0,
      .modifiers = { .frames_to_open_barrier = -2, .satisfaction_daily_change = 0.005 } },
    { .title = L"Optimize daily expenses",
      .description = L"Reduce daily expenses to save money and improve profitability",
      .max_level = 5,
      .price = 1000.0,
      .modifiers = { .daily_expenses = -100.0 } },
    { .title = L"Cleaning services",
      .description = L"Invest in cleaning services, to improve customer satisfaction. Adds "
                     L"additional daily expenses.",
      .max_level = 10,
      .price = 1000.0,
      .modifiers = { .satisfaction_daily_change = 0.03, .daily_expenses = 100.0 } },
    { .title = L"Price increases",
      .description =
        L"Increase the hourly rate of the parking, but you will lose some clients and satisfaction",
      .max_level = 5,
      .price = 1000.0,
      .modifiers = { .hourly_rate = 2.0,
                     .satisfaction_daily_change = -0.05,
                     .attractiveness = -0.05 } },
    { .title = L"Employee satisfaction",
      .description = L"Improve working conditions to improve service quality",
      .max_level = 3,
      .price = 1000.0,
      .modifiers = { .satisfaction = 0.1 } },
    { .title = L"Prestige boost",
      .description = L"Improve the parking's prestige to attract better clients",
      .max_level = 3,
      .price = 1000.0,
      .modifiers = { .prestige = 0.1 } },
    { .title = L"Sabotage the competition",
      .description = L"Steal clients from your competitors by writing bad reviews on their parking",
      .max_level = 3,
      .price = 1000.0,
      .modifiers = { .attractiveness = 0.1 } }
};

const uint8_t UPGRADE_COUNT = sizeof(UPGRADES) / sizeof(UpgradeDescription);
