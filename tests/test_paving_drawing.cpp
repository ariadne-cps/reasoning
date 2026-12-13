/***************************************************************************
 *            tests/test_paving_drawing.cpp
 *
 *  Copyright  2026  Luca Geretti
 *
 ****************************************************************************/

/*
 *  This file is part of Ariadne Reasoning.
 *
 *  Ariadne Reasoning is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  Ariadne Reasoning is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Ariadne Reasoning. If not, see <https://www.gnu.org/licenses/>.
 */

/** @file tests/test_paving_drawing.cpp
 *  @brief Paving renderers migrated from Drawing to Reasoning.
 */

#include <memory>
#include <type_traits>

#include "evolution/located_projection.hpp"
#include "logging/test_runner.hpp"
#include "paving/robdd_paving.hpp"
#include "reasoning/paving_drawing.hpp"
#include "rendering/null_rendering.hpp"

#include "ariadne-testing.hpp"

using namespace Ariadne;

class PavingDrawingCanvas final : public NullCanvas {
  public:
    Nat boundaries = 0u;
    Void fill_boundary(const List<Point2d>&) override { ++boundaries; }
};

class TestPavingDrawing : public Ariadne::Testing::ContextFixture {
  public:
    using ContextFixture::ContextFixture;

    Void test_generic_paving_and_figure_ownership() {
        static_assert(not std::is_base_of_v<Drawable2dInterface, SubPavingInterface>);
        static_assert(not std::is_base_of_v<Drawable2dInterface, BinaryTreePaving>);

        Grid grid(2u);
        BinaryTreePaving tree(grid);
        tree.adjoin(GridCell(grid, 0u, BinaryWord()));

        PavingDrawingCanvas canvas;
        Projection2d projection(2u, 0u, 1u);
        PavingDrawing::draw(canvas, projection, static_cast<const SubPavingInterface&>(tree));
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 1u);

        Figure figure(ApproximateBoxType({
                          {-2, +2},
                          {-2, +2}
        }),
                      projection);
        Paving handle(new BinaryTreePaving(tree));
        SubPaving borrowed(static_cast<const SubPavingInterface&>(tree));
        PavingDrawing::draw(figure, static_cast<const SubPavingInterface&>(tree));
        PavingDrawing::draw(figure, handle);
        PavingDrawing::draw(figure, borrowed);
        PavingDrawing::draw(figure, static_cast<const SubPavingInterface&>(tree));
        PavingDrawing::draw(figure, static_cast<const SubPavingInterface&>(tree));
        PavingDrawing::draw(figure, handle);
        PavingDrawing::draw(figure, borrowed);

        // Figure has taken clones, not borrowed references to the original.
        figure._paint_all(canvas);
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 8u);
    }

    Void test_cells_and_borrowed_binary_tree_views() {
        GridCell cell(Grid(1u), 0u, BinaryWord("01"));
        BinaryTreePaving set(cell);
        auto product_set = product(cell, set);
        PavingDrawingCanvas canvas;
        Projection2d projection(2u, 0u, 1u);

        PavingDrawing::draw(canvas, projection, *product_set.begin());
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 1u);
        PavingDrawing::draw(canvas, projection,
                            static_cast<const SubPavingInterface&>(product_set));
        ARIADNE_TESTING_PROVE(canvas.boundaries >= 2u);

        const BinaryTreeSubpaving& subpaving = product_set;
        PavingDrawing::draw(canvas, projection, subpaving);
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 3u);
        BinaryTreePaving empty_paving(2u);
        PavingDrawing::draw(canvas, projection,
                            static_cast<const BinaryTreeSubpaving&>(empty_paving));
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 3u);

        Figure figure(ApproximateBoxType({
                          {-2, +2},
                          {-2, +2}
        }),
                      projection);
        PavingDrawing::draw(figure, *product_set.begin());
        PavingDrawing::draw(figure, subpaving);
        PavingDrawing::draw(figure, *product_set.begin());
        PavingDrawing::draw(figure, *product_set.begin());
        PavingDrawingCanvas figure_canvas;
        figure._paint_all(figure_canvas);
        ARIADNE_TESTING_EXPECT_EQUAL(figure_canvas.boundaries, 4u);
    }

    Void test_drawable_clone_and_draw() {
        GridCell cell(Grid(2u), 0u, BinaryWord("0"));
        PavingDrawing::GridCellDrawable cell_drawable(cell);
        std::unique_ptr<PavingDrawing::GridCellDrawable> cell_copy(cell_drawable.clone());
        ARIADNE_TESTING_EXPECT_EQUAL(cell_copy->dimension(), 2u);
        PavingDrawingCanvas canvas;
        Projection2d projection(2u, 0u, 1u);
        cell_copy->draw(canvas, projection);
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 1u);

        // A branch view keeps its owning paving alive for the drawable's
        // lifetime, so the cloned subpaving never references freed nodes.
        BinaryTreePaving owner(Grid(2u));
        owner.set_root_cell(true);
        PavingInterface& iface = owner;
        SubPaving view = iface.branch(false);
        PavingDrawing::SubPavingDrawable sub_drawable(static_cast<const SubPavingInterface&>(view));
        std::unique_ptr<PavingDrawing::SubPavingDrawable> sub_copy(sub_drawable.clone());
        ARIADNE_TESTING_EXPECT_EQUAL(sub_copy->dimension(), 2u);
        sub_copy->draw(canvas, projection);
        ARIADNE_TESTING_PROVE(canvas.boundaries >= 2u);
    }

    Void test_augmented_paving_graph_and_cloning() {
        static_assert(not std::is_base_of_v<Drawable2dInterface, AugmentedPaving>);
        Grid grid(2u);
        EffectiveVectorMultivariateFunction f =
            EffectiveVectorMultivariateFunction::identity(2u);
        AugmentedPaving paving(grid, f);
        paving.adjoin_outer_approximation(ExactBoxType({
                                              {-1, 1},
                                              {-1, 1}
        }),
                                          2u);
        Projection2d projection(4u, 0u, 1u);
        PavingDrawingCanvas canvas;
        PavingDrawing::draw(canvas, projection, paving);
        ARIADNE_TESTING_PROVE(canvas.boundaries > 0u);

        PavingDrawing::AugmentedPavingDrawable drawable(paving);
        ARIADNE_TESTING_EXPECT_EQUAL(paving.dimension(), 2u);
        ARIADNE_TESTING_EXPECT_EQUAL(drawable.dimension(), 4u);
        ARIADNE_TESTING_EXPECT_EQUAL(drawable.dimension(),
                                     paving.state_auxiliary_paving().dimension());
        std::unique_ptr<Drawable2dInterface> copy(drawable.clone());
        ARIADNE_TESTING_EXPECT_EQUAL(copy->dimension(), drawable.dimension());
        copy->draw(canvas, projection);
        ARIADNE_TESTING_PROVE(canvas.boundaries > 0u);

        Figure figure(ApproximateBoxType({
                          {-2, +2},
                          {-2, +2},
                          {-2, +2},
                          {-2, +2}
        }),
                      projection);
        PavingDrawing::draw(figure, paving);
        PavingDrawing::draw(figure, paving);
        const Nat previous = canvas.boundaries;
        figure._paint_all(canvas);
        ARIADNE_TESTING_PROVE(canvas.boundaries > previous);
    }

    Void test_located_paving_projection() {
        RealVariable x("x"), y("y");
        const RealSpace space({x, y});
        const DiscreteLocation q(1);
        const Grid grid(2u);
        BinaryTreePaving tree(grid);
        tree.adjoin(GridCell(grid, 0u, BinaryWord()));

        const Located<BinaryTreePaving> located(q, tree);
        ARIADNE_TESTING_PROVE(located.location() == q);

        PavingDrawingCanvas canvas;
        with_projected_location(located, space, x, y,
                                [&](const Projection2d& projection, const BinaryTreePaving& value) {
                                    PavingDrawing::draw(canvas, projection,
                                                        static_cast<const SubPavingInterface&>(value));
                                });
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 1u);
    }

    Void test_selected_hybrid_family_location() {
        RealVariable x("x"), y("y");
        const DiscreteLocation q1(1), q2(2);
        MonolithicHybridSpace spaces;
        spaces.new_location(q1, RealSpace({x, y}));
        spaces.new_location(q2, RealSpace({x, y}));
        Hybrid<BinaryTreePaving> family(
            HybridSpace(spaces),
            [](const DiscreteLocation&, const RealSpace& space) {
                return BinaryTreePaving(Grid(space.dimension()));
            });

        ARIADNE_TESTING_PROVE(family.has_location(q2));
        ARIADNE_TESTING_PROVE(not family.has_value(q2));
        const Grid grid(2u);
        family[q1].adjoin(GridCell(grid, 0u, BinaryWord()));
        const Hybrid<BinaryTreePaving>& selected_family = family;

        PavingDrawingCanvas canvas;
        with_projected_location(selected_family, q1, x, y,
                                [&](const Projection2d& projection, const BinaryTreePaving& value) {
                                    PavingDrawing::draw(canvas, projection,
                                                        static_cast<const SubPavingInterface&>(value));
                                });
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 1u);
        ARIADNE_TESTING_PROVE(not selected_family.has_value(q2));

        // An explicit RealSpace also supports families without a stored
        // HybridSpace; no auto-materialisation is performed for drawing.
        PavingDrawingCanvas explicit_space_canvas;
        with_projected_location(selected_family, q1, RealSpace({x, y}),
                                x, y,
                                [&](const Projection2d& projection, const BinaryTreePaving& value) {
                                    PavingDrawing::draw(explicit_space_canvas, projection,
                                                        static_cast<const SubPavingInterface&>(value));
                                });
        ARIADNE_TESTING_EXPECT_EQUAL(explicit_space_canvas.boundaries, 1u);
    }

    Void test_robdd_storage_drawing() {
        Grid grid(2u);
        auto manager = std::make_shared<RobddManager>();
        RobddPaving paving(manager, grid);
        paving.adjoin(GridCell(grid, 0u, BinaryWord()));
        PavingDrawingCanvas canvas;
        PavingDrawing::draw(canvas, Projection2d(2u, 0u, 1u),
                            static_cast<const SubPavingInterface&>(paving));
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 1u);
    }
};

int main(int argc, char** argv) {
    ARIADNE_TESTING_SUITE("test_paving_drawing");
    ARIADNE_TESTING_ADD_TEST(TestPavingDrawing, test_generic_paving_and_figure_ownership);
    ARIADNE_TESTING_ADD_TEST(TestPavingDrawing, test_cells_and_borrowed_binary_tree_views);
    ARIADNE_TESTING_ADD_TEST(TestPavingDrawing, test_drawable_clone_and_draw);
    ARIADNE_TESTING_ADD_TEST(TestPavingDrawing, test_augmented_paving_graph_and_cloning);
    ARIADNE_TESTING_ADD_TEST(TestPavingDrawing, test_located_paving_projection);
    ARIADNE_TESTING_ADD_TEST(TestPavingDrawing, test_selected_hybrid_family_location);
    ARIADNE_TESTING_ADD_TEST(TestPavingDrawing, test_robdd_storage_drawing);
    return Ariadne::Testing::run_logging_suite(ariadne_test_suite, argc, argv);
}
