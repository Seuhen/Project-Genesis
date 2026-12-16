#include <iostream>

// Keep the suites independently authored, but link and run them from one
// executable so the submission has a single, reproducible test target.
int run_singly_linked_list_suite();
int run_array_2d_suite();
int run_stack_suite();
int run_circular_queue_suite();
int run_graph_suite();
int run_bfs_suite();
int run_binary_search_tree_suite();
int run_hash_table_suite();
int run_game_suite();
int run_world_navigation_suite();
int run_resource_suite();
int run_recipe_registry_suite();
int run_crafting_suite();
int run_presentation_suite();
int run_panel_suite();
int run_academic_suite();
int run_save_suite();
int run_economy_suite();
int run_adventure_suite();

int main()
{
    constexpr int suite_count = 19;
    int failed = 0;
    failed += run_singly_linked_list_suite() != 0;
    failed += run_array_2d_suite() != 0;
    failed += run_stack_suite() != 0;
    failed += run_circular_queue_suite() != 0;
    failed += run_graph_suite() != 0;
    failed += run_bfs_suite() != 0;
    failed += run_binary_search_tree_suite() != 0;
    failed += run_hash_table_suite() != 0;
    failed += run_game_suite() != 0;
    failed += run_world_navigation_suite() != 0;
    failed += run_resource_suite() != 0;
    failed += run_recipe_registry_suite() != 0;
    failed += run_crafting_suite() != 0;
    failed += run_presentation_suite() != 0;
    failed += run_panel_suite() != 0;
    failed += run_academic_suite() != 0;
    failed += run_save_suite() != 0;
    failed += run_economy_suite() != 0;
    failed += run_adventure_suite() != 0;

    if (failed != 0) {
        std::cerr << failed << " of " << suite_count << " suites failed.\n";
        return 1;
    }
    std::cout << "All " << suite_count << " suites passed.\n";
    return 0;
}
